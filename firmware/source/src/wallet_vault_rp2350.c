#include "wallet_vault_rp2350.h"
#include "bn_flash_profile.h"
#include <string.h>

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "Vault flash adapter is DEV/testnet only"
#endif
#if defined(BWT_VAULT_RP2350_HOST_TEST)
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#error "Host mocks must never be compiled for a device"
#endif
#define RAMFUNC(name) name
#else
#include "pico.h"
#include "pico/bootrom.h"
#include "wallet_device_policy.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/structs/accessctrl.h"
#include "hardware/structs/clocks.h"
#include "hardware/structs/m33.h"
#include "hardware/structs/m33_eppb.h"
#include "hardware/structs/psm.h"
#include "hardware/structs/qmi.h"
#include "hardware/structs/resets.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/sysinfo.h"
#include "hardware/structs/ticks.h"
#include "hardware/structs/watchdog.h"
#include "wallet_platform.h"
#include "wallet_entropy_rp2350.h"
#include "bw_firmware_check.h"
#include "ns_usb/secure_usb.h"
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
#if !PICO_RP2350 || !PICO_NO_FLASH || PICO_COPY_TO_RAM || BWT_DEV_FLASH || !BWT_NS_USB
#error "Requires the separate RP2350 no_flash candidate"
#endif
#elif !PICO_RP2350 || !PICO_COPY_TO_RAM || PICO_NO_FLASH || !BWT_DEV_FLASH || !BWT_NS_USB
#error "Requires the exact RP2350 Secure copy_to_ram NS-USB development target"
#endif
#if !defined(__ARM_FEATURE_CMSE) || __ARM_FEATURE_CMSE != 3
#error "Secure ARM build with -mcmse required"
#endif
_Static_assert(PICO_FLASH_SIZE_BYTES==BW_VAULT_FLASH_BYTES,"Wrong flash capacity");
_Static_assert(FLASH_PAGE_SIZE==256 && FLASH_SECTOR_SIZE==4096,"Unexpected geometry");
#define RAMFUNC(name) __no_inline_not_in_flash_func(name)
#endif

enum {OP_IDENTIFY,OP_ERASE,OP_PROGRAM,OP_SFDP};
static bw_vault_hw_report report;
static uint8_t stage[256];
static bn_sfdp_capture sfdp_capture;
static bn_sfdp_status sfdp_status;
static uint8_t erased,written;
static bool busy;
static bool platform_guard(void);
static bool platform_identity(void);
static bool platform_firmware(void);
static bool platform_buffer(const void *p,size_t n);
static bool platform_operation(unsigned op,uint32_t offset,uint8_t *data);
static const volatile uint8_t *platform_read(uint32_t offset);
static bool platform_entropy(uint8_t out[32]);

static void RAMFUNC(wipe)(void *p,size_t n) {
    volatile uint8_t *b=p;while(n--)*b++=0;
}
enum {GUARD_EQUAL,GUARD_AT_LEAST,GUARD_BELOW};
/* Only RAM writes. Each volatile operand is evaluated once by the caller;
 * comparison order and short-circuit behavior remain the original policy. */
static bool RAMFUNC(guard_check)(bw_vault_guard_code code,uint32_t actual,
                                uint32_t expected,unsigned comparison) {
    bool ok=comparison==GUARD_AT_LEAST?actual>=expected:
            comparison==GUARD_BELOW?actual<expected:actual==expected;
    if(!ok && report.guard_code==BW_VAULT_GUARD_NONE) {
        report.guard_code=(uint32_t)code;
        report.guard_actual=actual;report.guard_expected=expected;
    }
    return ok;
}
#define GUARD(code,actual,expected) guard_check(BW_VAULT_GUARD_##code,(actual),(expected),GUARD_EQUAL)
static bool fail(bw_vault_hw_error error) {
    report.ready=false;report.failed=true;report.error=error;
    wipe(&sfdp_capture,sizeof sfdp_capture);
    wipe(stage,sizeof stage);erased=written=0;busy=false;return false;
}
void bw_vault_rp2350_disable(void) {(void)fail(BW_VAULT_HW_DISABLED);}
bw_vault_hw_report bw_vault_rp2350_report(void) {return report;}
static uint32_t slot_offset(unsigned slot) {
    return BW_VAULT_SLOT0_OFFSET+slot*BW_VAULT_SLOT_BYTES;
}
static bool admit(void *context) {
    if(context!=&report || !report.ready || report.failed || busy)return false;
    if(!platform_guard())return fail(BW_VAULT_HW_BOUNDARY);
    return true;
}
static bool read_slot(void *context,unsigned slot,size_t offset,uint8_t *out,size_t length) {
    if(slot>1 || !length || length>512 || offset>BW_VAULT_MAX_RECORD_BYTES-length || !platform_buffer(out,length))return false;
    wipe(out,length);
    if(!admit(context))return false;
    const volatile uint8_t *source=platform_read(slot_offset(slot)+(uint32_t)offset);
    for(size_t i=0;i<length;++i)out[i]=source[i];
    if(!platform_guard()){wipe(out,length);return fail(BW_VAULT_HW_BOUNDARY);}
    return true;
}
static bool erase_slot(void *context,unsigned slot) {
    if(slot>1 || !admit(context))return false;
    if(!platform_firmware())return fail(BW_VAULT_HW_FIRMWARE);
    busy=true;bool ok=platform_operation(OP_ERASE,slot_offset(slot),NULL);
    if(!ok)return fail(report.error?report.error:BW_VAULT_HW_WATCHDOG);
    if(!platform_guard())return fail(BW_VAULT_HW_BOUNDARY);
    erased|=(uint8_t)(1u<<slot);written&=(uint8_t)~(7u<<(3u*slot));busy=false;return true;
}
static bool program_slot(void *context,unsigned slot,size_t offset,const uint8_t *data,size_t length) {
    if(slot>1 || (offset!=0 && offset!=256 && offset!=512) || length!=256 || !platform_buffer(data,length) || !admit(context))return false;
    unsigned bit=1u<<(slot*3u+(unsigned)(offset/256u));
    if(!(erased&(1u<<slot)) || (written&bit))return false;
    if(!platform_firmware())return fail(BW_VAULT_HW_FIRMWARE);
    const volatile uint8_t *p=platform_read(slot_offset(slot)+(uint32_t)offset);
    for(size_t i=0;i<256;++i)if(p[i]!=0xff)return fail(BW_VAULT_HW_READBACK);
    memcpy(stage,data,256);busy=true;
    bool ok=platform_operation(OP_PROGRAM,slot_offset(slot)+(uint32_t)offset,stage);
    if(!ok)return fail(report.error?report.error:BW_VAULT_HW_WATCHDOG);
    wipe(stage,sizeof stage);
    if(!platform_guard())return fail(BW_VAULT_HW_BOUNDARY);
    written|=(uint8_t)bit;busy=false;return true;
}
static bool random_bytes(void *context,uint8_t *out,size_t length) {
    if(!length || length>32 || !platform_buffer(out,length))return false;
    wipe(out,length);if(!admit(context))return false;
    uint8_t entropy[32];busy=true;
    bool ok=platform_entropy(entropy);
    if(ok)memcpy(out,entropy,length);
    wipe(entropy,sizeof entropy);busy=false;
    if(!ok){wipe(out,length);return fail(BW_VAULT_HW_ENTROPY);}
    if(!platform_guard()){wipe(out,length);return fail(BW_VAULT_HW_BOUNDARY);}
    return true;
}
bool bw_vault_rp2350_init(bw_vault_io *out) {
    if(!platform_buffer(out,sizeof *out))return false;
    wipe(out,sizeof *out);
    if(report.ready || report.failed || busy)return false;
    if(!platform_guard())return fail(BW_VAULT_HW_CONTEXT);
    if(!platform_identity())return fail(BW_VAULT_HW_IDENTITY);
    if(!platform_firmware())return fail(BW_VAULT_HW_FIRMWARE);
    uint8_t id[4]={0x9f,0,0,0};
    busy=true;bool ok=platform_operation(OP_IDENTIFY,0,id);busy=false;
    report.jedec_id=(uint32_t)id[1]<<16|(uint32_t)id[2]<<8|id[3];wipe(id,sizeof id);
    if(!ok)return fail(BW_VAULT_HW_WATCHDOG);
    if(report.jedec_id==0 || report.jedec_id==UINT32_C(0xffffff))return fail(BW_VAULT_HW_IDENTITY);
    /* Public capability discovery, not a manufacturer allowlist. Collection
     * stays inside the existing Secure/IRQ-off/live-watchdog boundary; parser
     * runs after XIP restoration. No status-register or addressing-mode writes. */
    sfdp_status=BN_SFDP_IO;
    busy=true;ok=platform_operation(OP_SFDP,0,(uint8_t *)&sfdp_capture);busy=false;
    if(!ok)return fail(BW_VAULT_HW_WATCHDOG);
    bn_flash_profile qualified;
    memset(&qualified,0,sizeof qualified);
    if(sfdp_status==BN_SFDP_OK)
        sfdp_status=bn_sfdp_validate(&sfdp_capture,report.jedec_id,&qualified);
    wipe(&sfdp_capture,sizeof sfdp_capture);
    wipe(&qualified,sizeof qualified);
    if(sfdp_status!=BN_SFDP_OK)return fail(BW_VAULT_HW_IDENTITY);
    if(!platform_guard())return fail(BW_VAULT_HW_BOUNDARY);
    report.ready=true;
    *out=(bw_vault_io){&report,read_slot,erase_slot,program_slot,random_bytes};return true;
}

#if !defined(BWT_VAULT_RP2350_HOST_TEST)
#define SEC_ACCESS (ACCESSCTRL_ROM_CORE0_BITS|ACCESSCTRL_ROM_SP_BITS)
#define QUIET (RESETS_RESET_DMA_BITS|RESETS_RESET_PIO0_BITS|RESETS_RESET_PIO1_BITS|RESETS_RESET_PIO2_BITS|RESETS_RESET_USBCTRL_BITS)
#define WDT_US UINT32_C(2000000)
extern uint8_t __flash_binary_start[],__flash_binary_end[];
extern uint8_t __ram_text_start__[],__ram_text_end__[];
extern uint8_t __data_start__[],__data_end__[];
static bool platform_buffer(const void *p,size_t n) {
    uintptr_t a=(uintptr_t)p;
    return p && n && n<=UINT32_C(0x40000) && a>=UINT32_C(0x20000000) && a<=UINT32_C(0x20040000)-n;
}
static bool code_ram(uintptr_t p) {
    p&=~(uintptr_t)1;
    return (p>=(uintptr_t)__ram_text_start__ && p<(uintptr_t)__ram_text_end__) ||
        (p>=(uintptr_t)__data_start__ && p<(uintptr_t)__data_end__);
}
static bool RAMFUNC(quiet_hardware)(void) {
    uint32_t ipsr,control;
    __asm volatile("mrs %0,ipsr\nmrs %1,control":"=r"(ipsr),"=r"(control));
    return GUARD(SECURE,pico_processor_state_is_nonsecure(),0u) &&
        GUARD(IPSR,ipsr,0u) && GUARD(CONTROL,control&3u,0u) && GUARD(CORE,sio_hw->cpuid,0u) &&
        GUARD(CORE1_OFF,psm_hw->frce_off&PSM_FRCE_OFF_PROC1_BITS,PSM_FRCE_OFF_PROC1_BITS) &&
        GUARD(CORE1_DONE,psm_hw->done&PSM_DONE_PROC1_BITS,0u) &&
        GUARD(BOOTRAM_OFF,psm_hw->frce_off&PSM_FRCE_OFF_BOOTRAM_BITS,0u) &&
        GUARD(BOOTRAM_DONE,psm_hw->done&PSM_DONE_BOOTRAM_BITS,PSM_DONE_BOOTRAM_BITS) &&
        GUARD(RESET,resets_hw->reset&QUIET,QUIET) && GUARD(RESET_DONE,resets_hw->reset_done&QUIET,0u) &&
        GUARD(NMI0,eppb_hw->nmi_mask[0],0u) && GUARD(NMI1,eppb_hw->nmi_mask[1],0u) &&
        GUARD(NMI_PENDING,m33_hw->icsr&M33_ICSR_PENDNMISET_BITS,0u) &&
        guard_check(BW_VAULT_GUARD_VTOR_MIN,m33_hw->vtor,UINT32_C(0x20000000),GUARD_AT_LEAST) &&
        guard_check(BW_VAULT_GUARD_VTOR_LIMIT,m33_hw->vtor,UINT32_C(0x2003a000),GUARD_BELOW) &&
        GUARD(ATRANS0,qmi_hw->atrans[0],QMI_ATRANS0_RESET) && GUARD(ATRANS1,qmi_hw->atrans[1],QMI_ATRANS1_RESET) &&
        GUARD(ATRANS2,qmi_hw->atrans[2],QMI_ATRANS2_RESET) && GUARD(ATRANS3,qmi_hw->atrans[3],QMI_ATRANS3_RESET) &&
        GUARD(ROM,accessctrl_hw->rom,SEC_ACCESS) && GUARD(XIP_MAIN,accessctrl_hw->xip_main,SEC_ACCESS) &&
        GUARD(XIP_CTRL,accessctrl_hw->xip_ctrl,SEC_ACCESS) && GUARD(XIP_QMI,accessctrl_hw->xip_qmi,SEC_ACCESS) &&
        GUARD(XIP_AUX,accessctrl_hw->xip_aux,SEC_ACCESS) && GUARD(PADS_QSPI,accessctrl_hw->pads_qspi,SEC_ACCESS) &&
        GUARD(WATCHDOG_ACCESS,accessctrl_hw->watchdog,SEC_ACCESS) && GUARD(TICKS_ACCESS,accessctrl_hw->ticks,SEC_ACCESS) &&
        GUARD(PSM_ACCESS,accessctrl_hw->psm,SEC_ACCESS);
}
static bool platform_guard(void) {
    return quiet_hardware() && GUARD(USB_ACTIVE,bw_ns_usb_active(),0u) &&
        GUARD(WATCHDOG_ENABLED,watchdog_hw->ctrl&WATCHDOG_CTRL_ENABLE_BITS,0u) &&
        GUARD(BOUNDARY,bw_wallet_platform_boundary_ok(),1u);
}
static bool platform_identity(void) {
    if(rp2350_chip_version()!=3u || rp2350_rom_version()!=4u ||
       (sysinfo_hw->package_sel&SYSINFO_PACKAGE_SEL_BITS)!=0u)return false;
    uint32_t info[5]={0};
    rom_get_sys_info_fn fn=(rom_get_sys_info_fn)rom_func_lookup_inline(ROM_FUNC_GET_SYS_INFO);
    if(!fn)return false;
    int count=fn(info,5,SYS_INFO_CHIP_INFO|SYS_INFO_FLASH_DEV_INFO);
    /* SDK unique_id.c prints high device word then low word, big endian. */
    if(!bw_device_rom_identity_ok(info,count,SYS_INFO_CHIP_INFO|SYS_INFO_FLASH_DEV_INFO) ||
       (info[4]&UINT32_C(0xff00))!=UINT32_C(0x0c00))return false;
#if defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
    _Static_assert(BW_RELEASE_PT_FLAGS==(PT_INFO_PT_INFO|PT_INFO_PARTITION_LOCATION_AND_FLAGS|PT_INFO_PARTITION_ID),
        "Unexpected boot ROM partition interface");
    uint32_t words[BW_RELEASE_PT_WORDS]={0};
    int pt_count=rom_get_partition_table_info(words,BW_RELEASE_PT_WORDS,BW_RELEASE_PT_FLAGS);
    return bw_device_layout_ok(words,pt_count);
#else
    return true;
#endif
}
static bool platform_firmware(void) {
    bw_fw_report fw;
    bool ok=
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
        bw_firmware_candidate_sources_ok() &&
#else
        (uintptr_t)__flash_binary_start==XIP_BASE &&
        (uintptr_t)__flash_binary_end> XIP_BASE &&
        (uintptr_t)__flash_binary_end<=XIP_BASE+BW_VAULT_SLOT0_OFFSET &&
#endif
        (uintptr_t)__ram_text_start__>=UINT32_C(0x20000000) &&
        (uintptr_t)__ram_text_end__<=UINT32_C(0x2003a000) &&
        (uintptr_t)__data_start__>=UINT32_C(0x20000000) &&
        (uintptr_t)__data_end__<=UINT32_C(0x2003a000) &&
        code_ram((uintptr_t)platform_operation) && code_ram((uintptr_t)quiet_hardware) &&
        code_ram((uintptr_t)flash_range_erase) && code_ram((uintptr_t)flash_range_program) &&
        code_ram((uintptr_t)bn_sfdp_collect) && code_ram((uintptr_t)bn_sfdp_rp2350_read) &&
        code_ram((uintptr_t)flash_do_cmd_cs) && bw_firmware_check_run(&fw);
    wipe(&fw,sizeof fw);return ok;
}
#if defined(BWT_R5_AB) && BWT_R5_AB
bool bw_vault_rp2350_update_layout_ok(void) {
    return report.ready && !report.failed && !busy && platform_guard() && platform_identity();
}
#endif
#if defined(BWT_R5_AB) && BWT_R5_AB
_Static_assert(BW_R5_ATTEMPT_OFFSET==BW_ATTEMPT_SECTOR0_OFFSET && BW_R5_ATTEMPT_SIZE==8192u,"attempt partition mismatch");
static bool attempt_read(void *ctx,unsigned sector,unsigned page,uint8_t out[256]) {
    if(sector>1 || page>15 || !platform_buffer(out,256) || !admit(ctx))return false;
    uint32_t offset=BW_ATTEMPT_SECTOR0_OFFSET+sector*4096u+page*256u;
    const volatile uint8_t *src=platform_read(offset);
    for(unsigned i=0;i<256;i++)out[i]=src[i];
    if(!platform_guard()){wipe(out,256);return fail(BW_VAULT_HW_BOUNDARY);}
    return true;
}
static bool attempt_erase(void *ctx,unsigned sector) {
    if(sector>1 || !admit(ctx) || !platform_firmware())return false;
    busy=true;bool ok=platform_operation(OP_ERASE,BW_ATTEMPT_SECTOR0_OFFSET+sector*4096u,NULL);busy=false;
    return ok && platform_guard();
}
static bool attempt_program(void *ctx,unsigned sector,unsigned page,const uint8_t data[256]) {
    if(sector>1 || page>15 || !platform_buffer(data,256) || !admit(ctx) || !platform_firmware())return false;
    uint32_t offset=BW_ATTEMPT_SECTOR0_OFFSET+sector*4096u+page*256u;
    const volatile uint8_t *current=platform_read(offset);
    for(unsigned i=0;i<256;i++)if(current[i]!=255)return false;
    memcpy(stage,data,256);busy=true;bool ok=platform_operation(OP_PROGRAM,offset,stage);
    wipe(stage,sizeof stage);busy=false;return ok && platform_guard();
}
bool bw_vault_rp2350_attempt_io(bw_attempt_io *out) {
    if(!platform_buffer(out,sizeof(*out)))return false;
    memset(out,0,sizeof(*out));
    if(!admit(&report) || !platform_identity())return false;
    *out=(bw_attempt_io){&report,attempt_read,attempt_erase,attempt_program};return true;
}
#endif
static bool RAMFUNC(watchdog_clock_ok)(void) {
    return clocks_hw->clk[clk_ref].ctrl==CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC &&
        clocks_hw->clk[clk_ref].div==(1u<<CLOCKS_CLK_REF_DIV_INT_LSB) &&
        clocks_hw->clk[clk_ref].selected==(1u<<CLOCKS_CLK_REF_CTRL_SRC_VALUE_XOSC_CLKSRC) &&
        ticks_hw->ticks[TICK_WATCHDOG].ctrl==(TICKS_WATCHDOG_CTRL_ENABLE_BITS|TICKS_WATCHDOG_CTRL_RUNNING_BITS) &&
        ticks_hw->ticks[TICK_WATCHDOG].cycles==12u;
}
/* The complete critical section, including ROM wait and XIP restoration, is
 * RAM resident. No UI, logging, heap, entropy, USB or interrupt callbacks here.
 * SDK2.3.1 DEV copies BOOTRAM boot2 to Secure .bss before XIP exit.
 * The no_flash candidate instead restores XIP through ROM ENTER_CMD_XIP
 * (03h reads); it never copies/calls a flash-provided boot2. Packaged flash
 * boot initializes QSPI pads. Direct RAM download is NOT a supported test.
 * Its ROM calls operate on physical offsets; linear ATRANS is separately checked.
 * A stalled ROM cannot be canceled: a live hardware watchdog resets the chip. */
static bool RAMFUNC(platform_operation)(unsigned op,uint32_t offset,uint8_t *data) {
    bool extra_erase=false,extra_program=false;
#if defined(BWT_R5_AB) && BWT_R5_AB
    extra_erase=offset==BW_ATTEMPT_SECTOR0_OFFSET || offset==BW_ATTEMPT_SECTOR1_OFFSET;
    extra_program=offset>=BW_ATTEMPT_SECTOR0_OFFSET && offset<BW_ATTEMPT_SECTOR1_OFFSET+4096u && offset%256u==0;
#endif
    if(op>OP_SFDP ||
       (op==OP_IDENTIFY && (offset || !data)) ||
       (op==OP_SFDP && (offset || data!=(uint8_t *)&sfdp_capture)) ||
       (op==OP_ERASE && !extra_erase && offset!=BW_VAULT_SLOT0_OFFSET && offset!=BW_VAULT_SLOT1_OFFSET) ||
       (op==OP_PROGRAM && (!data || (!extra_program && offset!=BW_VAULT_SLOT0_OFFSET && offset!=BW_VAULT_SLOT0_OFFSET+256 && offset!=BW_VAULT_SLOT0_OFFSET+512 &&
           offset!=BW_VAULT_SLOT1_OFFSET && offset!=BW_VAULT_SLOT1_OFFSET+256 && offset!=BW_VAULT_SLOT1_OFFSET+512))))return false;
    uint32_t irq=save_and_disable_interrupts();
    if(!quiet_hardware() || (watchdog_hw->ctrl&WATCHDOG_CTRL_ENABLE_BITS) || !watchdog_clock_ok()) {
        restore_interrupts(irq);return false;
    }
    uint32_t saved_ctrl=watchdog_hw->ctrl&~WATCHDOG_CTRL_TIME_BITS;
    uint32_t saved_wdsel=psm_hw->wdsel,saved_scratch=watchdog_hw->scratch[4];
    const uint32_t wdsel=PSM_WDSEL_BITS&~(PSM_WDSEL_ROSC_BITS|PSM_WDSEL_XOSC_BITS);
    psm_hw->wdsel=wdsel;watchdog_hw->scratch[4]=0; /* Normal ROM boot after timeout. */
    watchdog_hw->load=WDT_US;watchdog_hw->ctrl=WATCHDOG_CTRL_ENABLE_BITS;
    __asm volatile("dsb sy\nisb sy":::"memory");
    bool running=false;uint32_t previous=WDT_US;
    for(unsigned i=0;i<10000;++i) {
        uint32_t remaining=watchdog_hw->ctrl&WATCHDOG_CTRL_TIME_BITS;
        if(remaining && remaining<previous){running=true;break;}
        if(remaining)previous=remaining;
    }
    bool ok=running && psm_hw->wdsel==wdsel &&
        (watchdog_hw->ctrl&~WATCHDOG_CTRL_TIME_BITS)==WATCHDOG_CTRL_ENABLE_BITS;
    if(ok) {
        if(op==OP_IDENTIFY) {
            uint8_t tx[4]={0x9f,0,0,0};flash_do_cmd(tx,data,4);wipe(tx,sizeof tx);
        } else if(op==OP_SFDP) {
            sfdp_status=bn_sfdp_collect(bn_sfdp_rp2350_read,NULL,&sfdp_capture);
        } else if(op==OP_ERASE)flash_range_erase(offset,4096);
        else flash_range_program(offset,data,256);
        ok=quiet_hardware() && watchdog_clock_ok() &&
            (watchdog_hw->ctrl&WATCHDOG_CTRL_ENABLE_BITS);
        /* Keep the watchdog armed THROUGH XIP readback: failed XIP restore
         * could otherwise stall the first load after a premature disarm. */
        if(ok && (op==OP_ERASE || op==OP_PROGRAM)) {
            const volatile uint8_t *readback=(const volatile uint8_t *)(uintptr_t)(XIP_BASE+offset);
            size_t count=op==OP_ERASE?4096u:256u;
            for(size_t i=0;i<count;++i) {
                if(readback[i]!=(op==OP_ERASE?0xff:data[i])) {
                    report.error=BW_VAULT_HW_READBACK;ok=false;break;
                }
            }
        }
    }
    watchdog_hw->ctrl=saved_ctrl;psm_hw->wdsel=saved_wdsel;watchdog_hw->scratch[4]=saved_scratch;
    __asm volatile("dsb sy\nisb sy":::"memory");
    restore_interrupts(irq);return ok;
}
static const volatile uint8_t *platform_read(uint32_t offset) {
    return (const volatile uint8_t *)(uintptr_t)(XIP_BASE+offset);
}
static bool platform_entropy(uint8_t out[32]) {
    bw_entropy_diag diag;
    bool ok=bw_entropy_rp2350_collect(out,&diag)==BW_ENTROPY_OK;
    wipe(&diag,sizeof diag);return ok;
}
#endif
