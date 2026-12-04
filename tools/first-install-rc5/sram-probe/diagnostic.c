/* UNSIGNED, public read-only JEDEC identity probe derived from CDC3. Never sign with any key.
 * No receive parser. Reads public policy and fixed JEDEC command 0x9f only.
 * Emits data BEFORE BOOTSEL reset: NSBOOT destroys main SRAM.
 * Does NOT establish that any erase/recovery action works on hardware.
 */
#include <stdio.h>
#include "bn_flash_profile.h"
#include "pico/stdlib.h"
#include "pico/runtime_init.h"
#include "pico/stdio_usb.h"
#include "pico/bootrom.h"
#include "boot/picoboot_constants.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/xip_cache.h"
#include "hardware/regs/otp_data.h"
#include "hardware/structs/otp.h"
#include "hardware/structs/sysinfo.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/psm.h"
#include "hardware/structs/qmi.h"
#include "hardware/structs/dma.h"
#include "hardware/structs/watchdog.h"
#include "hardware/structs/ticks.h"

#if !PICO_NO_FLASH || PICO_COPY_TO_RAM || !PICO_RP2350 || defined(__riscv)
#error "Secure ARM no_flash required"
#endif
#define WATCHDOG_US UINT32_C(10000000)
_Static_assert(WATCHDOG_US <= WATCHDOG_LOAD_BITS, "watchdog load width");
static uint32_t watchdog_entry;
static uint32_t watchdog_reason_entry;
static uint32_t boot_info[5];
static int boot_info_count;
static int watchdog_arm_rc;
static uint32_t watchdog_armed_ctrl;
static uint32_t watchdog_armed_tick;
static uint32_t jedec;
static const char nonce[33] = "e37c67c9b3804ad8a2c4788da12ce1d4";
static bn_sfdp_capture params;
static bn_flash_profile capabilities;
static bn_sfdp_status profile_status;

/* Runs after BSS initialization, before SDK resets/clocks.
 * No printf, timer, mutex or initialized SDK service is used in this hook.
 */
static void diagnostic_early(void) {
    watchdog_entry = watchdog_hw->ctrl;
    watchdog_reason_entry = watchdog_hw->reason;
    /* RAM_IMAGE uses a PSM reset, which does not reset the watchdog block.
     * Capture ROM boot context BEFORE replacing its scratch/reboot request.
     * The expired entry timer (CTRL=ENABLE, TIME=0) is expected on this path. */
    boot_info_count = rom_get_sys_info(boot_info, 5, SYS_INFO_BOOT_INFO);
    /* ROM sets BOOTSEL scratch vector and 1 MHz tick then returns. Max load
     * is 0xffffff us (~16.77 s). We select 10 s and feed only in bounded main
     * loops. Clock/power faults can defeat this nominal bound. */
    watchdog_arm_rc = rom_reboot(REBOOT2_FLAG_REBOOT_TYPE_BOOTSEL, 10000, 0, 0);
    watchdog_armed_ctrl = watchdog_hw->ctrl;
    watchdog_armed_tick = ticks_hw->ticks[TICK_WATCHDOG].ctrl;
}
PICO_RUNTIME_INIT_FUNC_RUNTIME(diagnostic_early, "00001");

static void feed(void) { watchdog_hw->load = WATCHDOG_US; }

static __attribute__((noreturn)) void reboot_bootsel(void) {
    rom_reboot(REBOOT2_FLAG_REBOOT_TYPE_BOOTSEL, 10, 0, 0);
    /* No watchdog feed: an existing armed timer also bounds this wait. */
    for (;;) __wfe();
}

static void status(uint32_t phase, uint32_t code) {
    feed();
    printf("STATUS phase=%u code=%u\n", (unsigned)phase, (unsigned)code);
    stdio_flush();
}

static __attribute__((noreturn)) void finish(uint32_t code) {
    feed();
    if (code == 0)
        printf("BN_JEDEC_PROBE1 RESULT PASS bytes=3 nonce=%s\n", nonce);
    else
        printf("BN_JEDEC_PROBE1 RESULT FAIL code=%u nonce=%s\n", (unsigned)code, nonce);
    stdio_flush();
    sleep_ms(2000);
    reboot_bootsel();
}

static uint32_t identity_error(void) {
    if (sio_hw->cpuid != 0 || pico_processor_state_is_nonsecure()) return 101;
    if (rp2350_chip_version() != 3 || rp2350_rom_version() != 4 ||
        (sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS) != 0) return 102;
    /* OTP_KEY_VALID is hardware access/debug-key status, NOT the four boot
     * key-valid bits in BOOT_FLAGS1. Bind the exact observed device status 1;
     * do not claim undocumented universal bit0 behavior. Actual boot policy
     * remains independently guarded by CRITICAL and all six raw rows below. */
    if (otp_hw->critical != 0 || otp_hw->key_valid != 1) return 103;
    /* Only public policy rows 0x48..0x4d, including redundant copies.
     * Never key/access/vault data and never OTP write APIs. */
    const volatile uint32_t *raw = (const volatile uint32_t *)OTP_DATA_RAW_BASE;
    for (uint32_t i = 0; i < 6; ++i)
        if (raw[OTP_DATA_BOOT_FLAGS0_ROW+i] != 0) return 110+i;
    return 0;
}

static uint32_t prepare_and_read(void) {
    for (uint32_t i = 0; i < NUM_DMA_CHANNELS; ++i)
        if (dma_hw->ch[i].ctrl_trig & (DMA_CH0_CTRL_TRIG_BUSY_BITS | DMA_CH0_CTRL_TRIG_EN_BITS)) return 140;
    hw_set_bits(&psm_hw->frce_off, PSM_FRCE_OFF_PROC1_BITS);
    for (uint32_t i = 0; (psm_hw->done & PSM_DONE_PROC1_BITS) && i < 1000000u; ++i) __nop();
    if (psm_hw->done & PSM_DONE_PROC1_BITS) return 150;
    for (uint32_t i = 0; i < 4; ++i) qmi_hw->atrans[i] = QMI_ATRANS0_RESET+i*0x400u;
    __dsb();
    for (uint32_t i = 0; i < 4; ++i)
        if (qmi_hw->atrans[i] != QMI_ATRANS0_RESET+i*0x400u) return 151;
    xip_cache_invalidate_all();
    flash_start_xip();
    uint32_t code = identity_error();
    if (code) return code;
    flash_flush_cache();
    const uint8_t tx[4] = {0x9f,0,0,0};
    uint8_t rx[4] = {0};
    flash_do_cmd(tx, rx, sizeof tx);
    jedec = ((uint32_t)rx[1]<<16)|((uint32_t)rx[2]<<8)|rx[3];
    if (jedec == 0 || jedec == 0xffffffu) return 180;
    profile_status = bn_sfdp_collect(bn_sfdp_rp2350_read, NULL, &params);
    if (profile_status == BN_SFDP_OK)
        profile_status = bn_sfdp_validate(&params, jedec, &capabilities);
    return 0;
}

int main(void) {
    /* No UART or stdin. USB control requests cannot request SDK reboot: both
     * baud-rate reset and vendor-reset interface are disabled at compile time. */
    if (!stdio_usb_init()) reboot_bootsel();
    absolute_time_t connect_deadline = make_timeout_time_ms(60000);
    while (!stdio_usb_connected()) {
        if (time_reached(connect_deadline)) reboot_bootsel();
        feed();
        sleep_ms(10);
    }
    sleep_ms(200);
    uint32_t code = 0;
    printf("BN_JEDEC_PROBE1 BEGIN nonce=%s\n", nonce);
    status(40, code);
    printf("STATE chip=%08x rom=%08x package=%08x critical=%08x accesskeys=%08x watchdog_entry=%08x\n",
        (unsigned)rp2350_chip_version(), (unsigned)rp2350_rom_version(),
        (unsigned)(sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS),
        (unsigned)otp_hw->critical, (unsigned)otp_hw->key_valid, (unsigned)watchdog_entry);
    printf("BOOT reason=%08x word=%08x diagnostic=%08x param0=%08x param1=%08x timer_ctrl=%08x\n",
        (unsigned)watchdog_reason_entry, (unsigned)boot_info[1], (unsigned)boot_info[2],
        (unsigned)boot_info[3], (unsigned)boot_info[4], (unsigned)watchdog_armed_ctrl);
    if (code) finish(code);
    if (watchdog_arm_rc != 0) finish(130);
    if (boot_info_count != 5 || boot_info[0] != SYS_INFO_BOOT_INFO) finish(171);
    /* Picotool 2.3.1 load -x selects RAM_IMAGE and the whole SRAM window from
     * binary start. Require exact boot type (no CHAINED flag) and parameters. */
    if (((boot_info[1] >> 8) & 0xff) != REBOOT2_FLAG_REBOOT_TYPE_RAM_IMAGE ||
        boot_info[3] != UINT32_C(0x20000000) || boot_info[4] != UINT32_C(0x00082000)) finish(172);
    if (watchdog_reason_entry != WATCHDOG_REASON_TIMER_BITS ||
        watchdog_entry != WATCHDOG_CTRL_ENABLE_BITS) finish(173);
    /* Explicit, verified takeover of the expired ROM timer. No arbitrary
     * active timer is accepted; reload/time/enable and tick must be valid. */
    uint32_t armed_time = watchdog_armed_ctrl & WATCHDOG_CTRL_TIME_BITS;
    if ((watchdog_armed_ctrl & ~WATCHDOG_CTRL_TIME_BITS) != WATCHDOG_CTRL_ENABLE_BITS ||
        armed_time == 0 || armed_time > WATCHDOG_US ||
        !(watchdog_armed_tick & TICKS_WATCHDOG_CTRL_ENABLE_BITS)) finish(174);
    if (!(watchdog_hw->ctrl & WATCHDOG_CTRL_ENABLE_BITS)) finish(141);
    code = identity_error();
    status(41, code);
    if (code) finish(code);
    /* Last flushed heartbeat before the protected preparation/read region.
     * No USB ISR, concurrent DMA or second core can run during this region. */
    status(50, 0);
    uint32_t irq_state = save_and_disable_interrupts();
    code = prepare_and_read();
    restore_interrupts(irq_state);
    status(57, code);
    if (code) finish(code);
    printf("IDENTITY jedec=%06x chip=%u rom=%u package=%u nonce=%s\n",
        (unsigned)jedec, (unsigned)rp2350_chip_version(),
        (unsigned)rp2350_rom_version(),
        (unsigned)(sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS), nonce);
    printf("PROFILE status=%u capacity=%u page=%u sector=%u pp_us=%u erase_us=%u\n",
           (unsigned)profile_status, (unsigned)capabilities.capacity_bytes,
           (unsigned)capabilities.page_bytes, (unsigned)capabilities.sector_bytes,
           (unsigned)capabilities.program_max_us, (unsigned)capabilities.erase_max_us);
    finish(0);
}
