/* Secure controller for a deliberately untrusted, polling Non-secure USB image.
 * No keys, private pointers or Secure entry points cross this interface. */
#include "secure_usb.h"
#include "ns_usb_abi.h"
#include "ns_usb_image.h"
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
#include "ram_candidate_image.h"
#endif
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#include "../wallet_protocol.h"
static bw_protocol protocol;
static uint8_t protocol_request[BW_NS_PROTOCOL_REQUEST_SIZE];
static uint8_t protocol_response[BW_PROTOCOL_MAX_RESPONSE];
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#include "../wallet_sign_transport.h"
#if defined(BWT_SD_PUBLIC_EXPORT)
static bw_sign_transport sign_transport __attribute__((section(".bw_secure_sign_transport"),aligned(32)));
#else
static bw_sign_transport sign_transport;
#endif
static unsigned sign_mode; /* 0 export, 1 upload, 2 signed-result */
_Static_assert(BW_NS_PROTOCOL_REQUEST_SIZE==BW_SIGN_MAX_REQUEST,"Signing request ABI");
#else
_Static_assert(BW_NS_PROTOCOL_REQUEST_SIZE==BW_PROTOCOL_HEADER_SIZE,"Request ABI");
#endif
_Static_assert(BW_NS_PROTOCOL_RESPONSE_MAX==BW_PROTOCOL_MAX_RESPONSE,"Reply ABI");
#endif
#include "../tz_probe.h"
#include <arm_cmse.h>
#include <string.h>
#include "pico.h"
#include "pico/time.h"
#include "hardware/irq.h"
#include "hardware/resets.h"
#include "hardware/sync.h"
#include "hardware/timer.h"
#include "hardware/structs/m33.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/usb.h"

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1 || !defined(BWT_NS_USB) || BWT_NS_USB != 1
#error "NS controller is restricted to the explicit development target"
#endif
#if !defined(__ARM_FEATURE_CMSE) || __ARM_FEATURE_CMSE != 3
#error "Controller must be Secure CMSE code"
#endif

typedef uint32_t (*ns_entry_t)(uint32_t, uint32_t) __attribute__((cmse_nonsecure_call));
static bool prepared, active;
static volatile bool call_armed;
static int alarm_id = -1;
static uint32_t generation;
static uint64_t call_deadline, export_deadline;
static enum bw_usb_status status;
volatile uint32_t bw_ns_usb_diagnostic;
volatile uint32_t bw_ns_usb_stage;
volatile bool bw_ns_usb_timeout_observed;
static volatile bw_ns_usb_snapshot snapshot;

static void barrier(void) {__asm volatile("dsb sy\nisb sy" ::: "memory");}
static void clear_bytes(void *p, size_t n) {volatile uint8_t *v=p;while(n--)*v++=0;}

/* Establish the disabled, isolated state explicitly before the NS MMIO probe.
 * PHY_ISO's documented power-up value is not assumed after a warm reset.
 * Never normalize controller-enable, host-mode or any other unexpected bit. */
static bool isolate_usb_main_ctrl(volatile uint32_t *reg,uint32_t *actual) {
    uint32_t value=*reg;
    *actual=value;
    if(value&~USB_MAIN_CTRL_PHY_ISO_BITS)return false;
    *reg=USB_MAIN_CTRL_PHY_ISO_BITS;
    barrier();
    *actual=*reg;
    return *actual==USB_MAIN_CTRL_PHY_ISO_BITS;
}

void bw_ns_usb_snapshot_read(bw_ns_usb_snapshot *out) {
    if(out)*out=snapshot;
}

static void snapshot_end(enum bw_ns_usb_end_reason reason) {
    if(snapshot.end_reason==BW_NS_USB_END_NONE)snapshot.end_reason=(uint32_t)reason;
}

static void snapshot_events(void) {
    /* Fixed public, non-read-to-clear registers. Sample before NS can service
     * IRQs; a zero sample cannot prove that no host event occurred. */
    snapshot.ints_seen|=usb_hw->ints;
    snapshot.sie_status=usb_hw->sie_status;
    snapshot.dev_addr=usb_hw->dev_addr_ctrl;
}

void bw_ns_usb_emergency_stop(void) {
    /* Preserve earlier samples; never add diagnostic MMIO in fault context. */
    snapshot_end(BW_NS_USB_END_FAULT);
    reset_block_mask(RESETS_RESET_USBCTRL_BITS);
    active=false;
    call_armed=false;
    status=BW_USB_FAILED;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    bw_protocol_close(&protocol);
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    bw_sign_close(&sign_transport);sign_mode=0;
#endif
    clear_bytes(protocol_request,sizeof protocol_request);
    clear_bytes(protocol_response,sizeof protocol_response);
#endif
    barrier();
}

static void __attribute__((noreturn)) fail(uint32_t diagnostic) {
    bw_ns_usb_diagnostic=diagnostic;
    bw_ns_usb_emergency_stop();
    bw_security_fault();
    for(;;)__asm volatile("wfi");
}

static void watchdog(uint alarm_num) {
    (void)alarm_num;
    if(call_armed) {
        bw_ns_usb_timeout_observed=true;
        fail(0x7101u);
    }
}

static bool thread_context(void) {
    uint32_t ipsr,control,primask,basepri,faultmask;
    __asm volatile("mrs %0,ipsr\nmrs %1,control\nmrs %2,primask\n"
                   "mrs %3,basepri\nmrs %4,faultmask"
                   :"=r"(ipsr),"=r"(control),"=r"(primask),"=r"(basepri),"=r"(faultmask));
    return ipsr==0u && (control&1u)==0u && primask==0u && basepri==0u &&
           faultmask==0u && sio_hw->cpuid==0u;
}

static bool code_ok(void) {
    /* Entire 64KiB executable region, including unused zero padding. The
     * immutable expected bytes stay in Secure flash, not writable NS memory. */
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
    /* Both compact sources are ROM-loaded into Secure SRAM before signature
     * validation. The omitted code tail is checked as zero, never ignored. */
    return bw_ns_candidate_code_matches((const uint8_t *)BW_NS_CODE_START);
#else
    return memcmp((const void *)BW_NS_CODE_START,bw_ns_image,
                  BW_NS_CODE_END-BW_NS_CODE_START)==0;
#endif
}

static bool reload_image(void) {
    clear_bytes((void *)BW_NS_CODE_START,BW_NS_STACK_TOP-BW_NS_CODE_START);
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
    memcpy((void *)BW_NS_CODE_START,bw_ns_image,BW_NS_CODE_SOURCE_SIZE);
    memcpy((void *)(BW_NS_CODE_START+BW_NS_DATA_SOURCE_OFFSET),
           bw_ns_initial_data,BW_NS_DATA_SOURCE_SIZE);
    barrier();
    return bw_ns_candidate_initial_matches((const uint8_t *)BW_NS_CODE_START);
#else
    memcpy((void *)BW_NS_CODE_START,bw_ns_image,BW_NS_IMAGE_SIZE);
    barrier();
    return memcmp((const void *)BW_NS_CODE_START,bw_ns_image,BW_NS_IMAGE_SIZE)==0;
#endif
}

static bool reject(uint32_t diagnostic) {
    if(!bw_ns_usb_diagnostic)bw_ns_usb_diagnostic=diagnostic;
    return false;
}

bool bw_ns_usb_prepare(void) {
    if(prepared || !thread_context())return reject(0x7301u);
    reset_block_mask(RESETS_RESET_USBCTRL_BITS);
    /* ROM-loader NVIC state is not part of our trust contract. USB events are
     * polled in NS; the Secure NVIC must never dispatch this peripheral. */
    irq_set_enabled(USBCTRL_IRQ,false);
    irq_clear(USBCTRL_IRQ);
    if((resets_hw->reset&RESETS_RESET_USBCTRL_BITS)==0u ||
       (resets_hw->reset_done&RESETS_RESET_USBCTRL_BITS)!=0u)return reject(0x7302u);
    /* Build constants are checked independently against the NS binary header. */
    const bw_ns_usb_api *api=(const bw_ns_usb_api *)bw_ns_image;
    if(api->magic!=BW_NS_USB_MAGIC || api->version!=BW_NS_USB_VERSION ||
       api->entry!=BW_NS_IMAGE_ENTRY || api->vector_table!=BW_NS_IMAGE_VECTORS ||
       api->data_start!=BW_NS_DATA_START || api->data_end!=BW_NS_DATA_END ||
       api->stack_top!=BW_NS_STACK_TOP || api->reserved ||
       BW_NS_IMAGE_SIZE>BW_NS_DATA_END-BW_NS_CODE_START)return reject(0x7303u);
    if(!reload_image())return reject(0x7304u);
    alarm_id=hardware_alarm_claim_unused(false);
    if(alarm_id<0)return reject(0x7305u);
    hardware_alarm_set_callback((uint)alarm_id,watchdog);
    irq_set_priority(hardware_alarm_get_irq_num((uint)alarm_id),0u);
    prepared=true;status=BW_USB_OFF;
    return true;
}

bool bw_ns_usb_boundary_ok(void) {
    if(bw_ns_usb_diagnostic)return false;
    if(!prepared || alarm_id<0)return reject(0x7401u);
    uint irq=hardware_alarm_get_irq_num((uint)alarm_id);
    uint32_t irq_errors=(!irq_is_enabled(irq)?1u:0u) | (irq_get_priority(irq)!=0u?2u:0u) |
        (irq_is_enabled(USBCTRL_IRQ)?4u:0u) | ((m33_hw->aircr&M33_AIRCR_PRIS_BITS)==0u?8u:0u);
    if(irq_errors)return reject(0x7410u|irq_errors);
    uint32_t reset=resets_hw->reset&RESETS_RESET_USBCTRL_BITS;
    uint32_t done=resets_hw->reset_done&RESETS_RESET_USBCTRL_BITS;
    bool ok=active ? reset==0u && done==RESETS_RESET_USBCTRL_BITS :
                     reset==RESETS_RESET_USBCTRL_BITS && done==0u;
    return ok || reject(0x7420u|(reset?1u:0u)|(done?2u:0u)|(active?4u:0u));
}

static uint32_t invoke(uint32_t op,uint32_t argument) {
    /* op is a fixed internal ABI operation, never a payload/private value. */
    bw_ns_usb_stage=0x100u|(op<<4)|0x0u;
    if(!thread_context() || !bw_tz_readback_ok() ||
       !bw_ns_usb_boundary_ok() || !code_ok())fail(0x7102u);
    bw_ns_usb_stage=0x100u|(op<<4)|0x1u;
    uint32_t bottom=BW_NS_STACK_BOTTOM,top=BW_NS_STACK_TOP,zero=0;
    m33_ns_hw->vtor=BW_NS_IMAGE_VECTORS;
    __asm volatile("msr msplim_ns,%0\nmsr msp_ns,%1\nmsr control_ns,%2\n"
                   "msr primask_ns,%2\nmsr basepri_ns,%2\nmsr faultmask_ns,%2"
                   ::"r"(bottom),"r"(top),"r"(zero):"memory");
    bw_ns_usb_stage=0x100u|(op<<4)|0x2u;
    ns_entry_t function=(ns_entry_t)cmse_nsfptr_create((ns_entry_t)(uintptr_t)BW_NS_IMAGE_ENTRY);
    call_deadline=time_us_64()+20000u;
    call_armed=true;
    bw_ns_usb_stage=0x100u|(op<<4)|0x3u;
    if(hardware_alarm_set_target((uint)alarm_id,from_us_since_boot(call_deadline)))fail(0x7103u);
    barrier();
    bw_ns_usb_stage=0x100u|(op<<4)|0x4u;
    uint32_t result=function(op,argument);
    bw_ns_usb_stage=0x100u|(op<<4)|0x5u;
    uint32_t saved=save_and_disable_interrupts();
    if(time_us_64()>=call_deadline){bw_ns_usb_timeout_observed=true;fail(0x7101u);}
    call_armed=false;
    bw_ns_usb_stage=0x100u|(op<<4)|0x6u;
    hardware_alarm_cancel((uint)alarm_id);
    restore_interrupts(saved);
    bw_ns_usb_stage=0x100u|(op<<4)|0x7u;
    /* Restore the isolated leaf-probe stack before returning to application. */
    bottom=UINT32_C(0x20041000);top=UINT32_C(0x20042000);
    __asm volatile("msr msplim_ns,%0\nmsr msp_ns,%1"::"r"(bottom),"r"(top):"memory");
    bw_ns_usb_stage=0x100u|(op<<4)|0x8u;
    if(!bw_tz_readback_ok() || !bw_ns_usb_boundary_ok() || !code_ok())fail(0x7104u);
    bw_ns_usb_stage=0x100u|(op<<4)|0x9u;
    return result;
}

static bool start_transport(const uint8_t *packet,size_t length,unsigned mode) {
    bw_ns_usb_stage=0x10u;
    if(!prepared || active || bw_ns_usb_diagnostic || !thread_context())return false;
    if(generation>=UINT32_MAX-1u)return false;
#if !defined(BWT_NATIVE_PROTOCOL) || !BWT_NATIVE_PROTOCOL
    bw_ns_usb_stage=0x11u;
    if(!packet || length<18u || length>BW_USB_PUBLIC_MAX ||
       !cmse_check_address_range((void *)packet,length,CMSE_MPU_READ) ||
       memcmp(packet,"BWT-PUB-2\n",10u)!=0 || memcmp(packet+length-4u,"END\n",4u)!=0)return false;
    bw_ns_usb_stage=0x12u;
    for(size_t i=0;i<length;++i)if(packet[i]!='\n' && (packet[i]<32u || packet[i]>126u))return false;
    bw_ns_usb_stage=0x13u;
    /* Source must be Secure SRAM, and disjoint from the NS reload destination. */
    uintptr_t source=(uintptr_t)packet;
    if(source<UINT32_C(0x20000000) || source>UINT32_C(0x20040000)-length)return false;
#else
    (void)packet;(void)length;
#endif
    const bw_ns_usb_snapshot empty_snapshot={0};
    snapshot=empty_snapshot;
    bw_ns_usb_stage=0x14u;
    if(!bw_tz_readback_ok() || !bw_ns_usb_boundary_ok() || !reload_image())fail(0x7105u);
    bw_ns_usb_stage=0x15u;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(mode) {
        if(mode>2u || !bw_signing_usb_gate() ||
           !bw_sign_start(&sign_transport,++generation,(uint32_t)(time_us_64()/1000u),
               mode==2u?BW_SIGN_MODE_RESULT:BW_SIGN_MODE_UPLOAD))return false;
        bw_protocol_close(&protocol);
    } else {
        bw_sign_close(&sign_transport);
        if(!bw_protocol_start(&protocol,++generation,(uint32_t)(time_us_64()/1000u)))return false;
    }
    sign_mode=mode;
#else
    (void)mode;
    if(!bw_protocol_start(&protocol,++generation,(uint32_t)(time_us_64()/1000u)))return false;
#endif
#else
    (void)mode;
    volatile bw_ns_usb_packet *mailbox=(volatile bw_ns_usb_packet *)BW_NS_DATA_START;
    memcpy((void *)mailbox->data,packet,length);
    mailbox->generation=++generation;
    mailbox->length=(uint32_t)length;
#endif
    barrier();
    bw_ns_usb_stage=0x16u;
    if(invoke(BW_NS_OP_BENIGN,0u)!=BW_NS_RESULT_BENIGN)fail(0x7106u);
    bw_ns_usb_stage=0x17u;
    unreset_block_mask(RESETS_RESET_USBCTRL_BITS);
    uint64_t deadline=time_us_64()+1000u;
    while((resets_hw->reset_done&RESETS_RESET_USBCTRL_BITS)==0u)
        if(time_us_64()>=deadline)fail(0x7107u);
    bw_ns_usb_stage=0x18u;
    active=true;
    export_deadline=time_us_64()+UINT64_C(60000000);
    /* RP2350 USB is IDAU-Exempt: SAU/TTA cannot prove this NS bus access.
     * Only after consuming local export approval, with NVIC USB disabled,
     * compare the actual fixed NS MMIO read against the Secure isolated value.
     * Require a disabled controller, explicitly set PHY_ISO, and verify it.
     * No TinyUSB init or pull-up/host enumeration occurs before this check
     * succeeds. */
    bw_ns_usb_stage=0x19u;
    uint32_t expected=0u;
    if(!isolate_usb_main_ctrl(&usb_hw->main_ctrl,&expected)) {
        bw_tz_diag_actual=expected;bw_tz_diag_expected=USB_MAIN_CTRL_RESET;
        fail(0x710du);
    }
    bw_ns_usb_stage=0x1au;
    uint32_t observed=invoke(BW_NS_OP_USB_READ,0u);
    if(observed!=expected) {
        bw_tz_diag_actual=observed;bw_tz_diag_expected=expected;
        fail(0x710eu);
    }
    bw_ns_usb_stage=0x1bu;
    uint32_t start_op=BW_NS_OP_START;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(sign_mode)start_op=BW_NS_OP_START_SIGN;
#endif
    if(invoke(start_op,(uint32_t)(time_us_64()/1000u))!=BW_NS_RESULT_IDLE)fail(0x7108u);
    snapshot.started=1u;
    snapshot.main_ctrl=usb_hw->main_ctrl;
    snapshot.muxing=usb_hw->muxing;
    snapshot.pwr=usb_hw->pwr;
    snapshot.sie_ctrl=usb_hw->sie_ctrl;
    snapshot_events();
    bw_ns_usb_stage=0x1fu;
    status=BW_USB_WAITING;
    return true;
}

#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
bool bw_ns_usb_protocol_begin(void) {return start_transport(NULL,0,0);}
bool bw_ns_usb_protocol_approve(const uint8_t *packet,size_t length) {
    if(!active || !thread_context())return false;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(sign_mode)return false;
#endif
    uintptr_t source=(uintptr_t)packet;
    if(!packet || !length || length>BW_USB_PUBLIC_MAX ||
       source<UINT32_C(0x20000000) || source>UINT32_C(0x20040000)-length ||
       !cmse_check_address_range((void *)packet,length,CMSE_MPU_READ)) {
        bw_protocol_revoke(&protocol);return false;
    }
    return bw_protocol_local_approve(&protocol,packet,length,
        (uint32_t)(time_us_64()/1000u),bw_tz_readback_ok() && bw_ns_usb_boundary_ok());
}
unsigned bw_ns_usb_protocol_state(void) {return (unsigned)protocol.state;}
#else
bool bw_ns_usb_begin(const uint8_t *packet,size_t length) {return start_transport(packet,length,0);}
#endif

#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
bool bw_ns_usb_sign_begin(bool result_mode) {return start_transport(NULL,0,result_mode?2u:1u);}
unsigned bw_ns_usb_sign_state(void) {return (unsigned)bw_sign_get_state(&sign_transport);}
const uint8_t *bw_ns_usb_sign_input(size_t *length) {
    if(active){if(length)*length=0;return NULL;}
    return bw_sign_committed_input(&sign_transport,length);
}
bool bw_ns_usb_sign_consume(void) {return !active && bw_sign_consume_input(&sign_transport);}
uint8_t *bw_ns_usb_sign_result(size_t *capacity) {
    if(active){if(capacity)*capacity=0;return NULL;}
    return bw_sign_result_buffer(&sign_transport,capacity);
}
bool bw_ns_usb_sign_publish(size_t length,const uint8_t digest[32]) {
    return !active && bw_sign_publish_result(&sign_transport,length,digest);
}
#endif

static void stop_transport(bool preserve_committed);

#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
/* Other development mains without an export-session policy must not release
 * public account bytes merely because the transport itself is still open. */
bool __attribute__((weak)) bw_export_usb_gate(void) {return false;}
#endif
static bool transport_gate_ok(void) {
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(sign_mode)return bw_signing_usb_gate();
#endif
    return bw_export_usb_gate();
#else
    return true;
#endif
}

enum bw_usb_status bw_ns_usb_poll(void) {
    bw_ns_usb_stage=0x20u;
    if(!active)return status;
    if(!transport_gate_ok()){bw_ns_usb_cancel();return status;}
    if(time_us_64()>=export_deadline){snapshot_end(BW_NS_USB_END_DEADLINE);bw_ns_usb_cancel();return status;}
    bw_ns_usb_stage=0x21u;
    snapshot_events();
    uint32_t result=invoke(BW_NS_OP_POLL,(uint32_t)(time_us_64()/1000u));
    /* The bounded NS call can cross the absolute deadline in either mode. */
    if(time_us_64()>=export_deadline) {
        snapshot_end(BW_NS_USB_END_DEADLINE);bw_ns_usb_cancel();return status;
    }
    if(!transport_gate_ok()) {
        bw_ns_usb_cancel();return status;
    }
    snapshot.last_result=result;
    if(snapshot.polls!=UINT32_MAX)snapshot.polls++;
    bw_ns_usb_stage=0x22u;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    const volatile bw_ns_protocol_mailbox *observed_box=(const volatile bw_ns_protocol_mailbox *)BW_NS_DATA_START;
    if(observed_box->connected==1u)snapshot.connected_seen=1u;
    bool protocol_open;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(sign_mode) {
        bw_sign_tick(&sign_transport,(uint32_t)(time_us_64()/1000u));
        protocol_open=sign_transport.open;
        if(protocol_open && sign_mode==1u && result==BW_NS_RESULT_DISCONNECTED &&
           bw_sign_get_state(&sign_transport)==BW_SIGN_COMMITTED) {
            snapshot_end(BW_NS_USB_END_DISCONNECT);
            stop_transport(true);return status;
        }
    } else
#endif
    {
        bw_protocol_tick(&protocol,(uint32_t)(time_us_64()/1000u),true);
        protocol_open=protocol.open;
    }
    if(!protocol_open || result==BW_NS_RESULT_DISCONNECTED ||
       result==BW_NS_RESULT_TRANSPORT_ERROR) {
        snapshot_end(!protocol_open?(protocol.state==BW_PROTOCOL_EXPIRED?
            BW_NS_USB_END_DEADLINE:BW_NS_USB_END_PROTOCOL):
            result==BW_NS_RESULT_DISCONNECTED?BW_NS_USB_END_DISCONNECT:BW_NS_USB_END_TRANSPORT);
        bw_ns_usb_cancel();return status;
    }
    if(result==BW_NS_RESULT_REQUEST) {
        volatile bw_ns_protocol_mailbox *box=(volatile bw_ns_protocol_mailbox *)BW_NS_DATA_START;
        /* NS is suspended here, has no IRQ/DMA access to this memory, and
         * supplies no pointer. Snapshot exactly one fixed-size hostile frame. */
        size_t request_length=box->rx_length;
        bool request_valid=request_length==BW_PROTOCOL_HEADER_SIZE;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(sign_mode)request_valid=request_length>=BW_SIGN_HEADER_SIZE && request_length<=sizeof protocol_request;
#endif
        if(!request_valid) {snapshot_end(BW_NS_USB_END_REQUEST);bw_ns_usb_cancel();return status;}
        memcpy(protocol_request,(const void *)box->rx,request_length);
        clear_bytes((void *)box->rx,sizeof box->rx);box->rx_length=0;
        size_t count;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(sign_mode)count=bw_sign_handle(&sign_transport,protocol_request,request_length,
            protocol_response,sizeof protocol_response,(uint32_t)(time_us_64()/1000u));
        else
#endif
        count=bw_protocol_handle(&protocol,protocol_request,request_length,
            protocol_response,sizeof protocol_response,(uint32_t)(time_us_64()/1000u),true);
        clear_bytes(protocol_request,sizeof protocol_request);
        if(!count) {snapshot_end(BW_NS_USB_END_PROTOCOL);bw_ns_usb_cancel();return status;}
        /* Public-account replies obey the same absolute release deadline as
         * signing replies, including time spent in Secure request handling. */
        if(time_us_64()>=export_deadline) {
            snapshot_end(BW_NS_USB_END_DEADLINE);bw_ns_usb_cancel();return status;
        }
        /* Revalidate after the hostile NS poll AND after Secure handling.
         * Neither account bytes nor signatures pass a revoked session gate. */
        if(!transport_gate_ok()) {
            bw_ns_usb_cancel();return status;
        }
        memcpy((void *)box->tx,protocol_response,count);
        clear_bytes(protocol_response,sizeof protocol_response);
        box->tx_length=(uint32_t)count;barrier();
        if(invoke(BW_NS_OP_REPLY,(uint32_t)(time_us_64()/1000u))!=BW_NS_RESULT_IDLE)
            {snapshot_end(BW_NS_USB_END_REPLY);bw_ns_usb_cancel();return status;}
        status=BW_USB_SENDING;
    } else if(result==BW_NS_RESULT_IDLE)status=BW_USB_WAITING;
    else if(result==BW_NS_RESULT_SENDING)status=BW_USB_SENDING;
    else {snapshot_end(BW_NS_USB_END_PROTOCOL);bw_ns_usb_cancel();return status;}
#else
    if(result==BW_NS_RESULT_IDLE)status=BW_USB_WAITING;
    else if(result==BW_NS_RESULT_SENDING)status=BW_USB_SENDING;
    else if(result==BW_NS_RESULT_QUEUED)status=BW_USB_QUEUED;
    else fail(0x7109u);
#endif
    /* QUEUED is not a PC acknowledgement. Keep polling until local cancel or
     * 60s expiry so outstanding IN packets can actually reach the host. */
    bw_ns_usb_stage=0x2fu;
    return status;
}

static void stop_transport(bool preserve_committed) {
    if(!prepared)return;
    if(!thread_context() || call_armed)fail(0x710au);
    snapshot_end(BW_NS_USB_END_LOCAL);
    reset_block_mask(RESETS_RESET_USBCTRL_BITS);
    active=false;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    bw_protocol_close(&protocol);
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(preserve_committed && sign_mode==1u && sign_transport.state==BW_SIGN_COMMITTED)
        bw_sign_disconnect(&sign_transport);
    else bw_sign_close(&sign_transport);
    sign_mode=0;
#else
    (void)preserve_committed;
#endif
    clear_bytes(protocol_request,sizeof protocol_request);
    clear_bytes(protocol_response,sizeof protocol_response);
#endif
    hardware_alarm_cancel((uint)alarm_id);
    clear_bytes((void *)BW_NS_DATA_START,BW_NS_STACK_TOP-BW_NS_DATA_START);
    barrier();
    status=bw_ns_usb_diagnostic?BW_USB_FAILED:BW_USB_OFF;
}

void bw_ns_usb_cancel(void) {stop_transport(false);}

bool bw_ns_usb_active(void) {return active;}
void bw_ns_usb_test_hang(void) {(void)invoke(BW_NS_OP_HANG,0u);fail(0x710bu);}
void bw_ns_usb_test_framebuffer(void) {
    (void)invoke(BW_NS_OP_CANARY,UINT32_C(0x2005c000));
    fail(0x710cu);
}
