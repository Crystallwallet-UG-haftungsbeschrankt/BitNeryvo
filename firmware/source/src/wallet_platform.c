/* Runtime evidence for the USB-free public-fixture UI. Never provisions OTP. */
#include "wallet_platform.h"
#include "wallet_bip39.h"
#include "tz_probe.h"
#include "pico.h"
#include "hardware/structs/otp.h"
#include "hardware/structs/sysinfo.h"
#include "hardware/regs/otp.h"
#include "hardware/regs/sysinfo.h"
#include "hardware/resets.h"
#include <string.h>
#if defined(BWT_NS_USB) && BWT_NS_USB
#include "ns_usb/secure_usb.h"
#endif

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "The wallet UI remains a test-only image"
#endif
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
#if !PICO_NO_FLASH || PICO_COPY_TO_RAM || BWT_DEV_FLASH
#error "RAM boot candidate requires SDK no_flash, never the DEV flash copy path"
#endif
#include "bw_firmware_check.h"
#include "boot_policy.h"
#elif defined(BWT_DEV_FLASH) && BWT_DEV_FLASH == 1
#if !defined(PICO_COPY_TO_RAM) || PICO_COPY_TO_RAM != 1 || PICO_NO_FLASH
#error "Flash development mode requires the dedicated SDK copy_to_ram image"
#endif
extern uint8_t __bw_ns_code_start[], __bw_ns_code_source[];
extern uint8_t __bw_ns_code_used_end[];
#elif !defined(PICO_NO_FLASH) || PICO_NO_FLASH != 1
#error "Only the explicit development target may boot from flash"
#endif
#if defined(LIB_PICO_STDIO_USB) && LIB_PICO_STDIO_USB
#error "The wallet UI must not link USB stdio"
#endif
#if defined(LIB_TINYUSB_DEVICE) && LIB_TINYUSB_DEVICE
#error "The wallet UI must not link a USB device stack"
#endif

static bool initialized;
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
/* DEBUGEN is an override of OTP disable, not a software debug-disable switch.
 * Zero+lock prevents this signed image reopening either debug path AFTER OTP
 * provisioning. On an unprovisioned board debug remains open. No OTP writes. */
static bool debug_override_locked(void) {
    return (otp_hw->debugen & OTP_DEBUGEN_BITS) == 0u &&
        (otp_hw->debugen_lock & OTP_DEBUGEN_LOCK_BITS) == OTP_DEBUGEN_LOCK_BITS;
}
static bool lock_debug_override(void) {
    otp_hw->debugen = 0u;
    __asm volatile("dsb sy\n\tisb sy" ::: "memory");
    if ((otp_hw->debugen & OTP_DEBUGEN_BITS) != 0u) return false;
    otp_hw->debugen_lock = OTP_DEBUGEN_LOCK_BITS;
    __asm volatile("dsb sy\n\tisb sy" ::: "memory");
    return debug_override_locked();
}
#endif

static bool public_bip39_known_answer(void) {
    static const char expected[] =
        "abandon abandon abandon abandon abandon abandon abandon abandon "
        "abandon abandon abandon abandon abandon abandon abandon abandon "
        "abandon abandon abandon abandon abandon abandon abandon art";
    uint8_t entropy[32] = {0}, recovered[32] = {0};
    char words[BWT_BIP39_MNEMONIC_CAPACITY] = {0};
    size_t recovered_len = 0;
    bool ok = bwt_bip39_from_entropy(entropy, sizeof entropy, words, sizeof words);
    ok = ok && strcmp(words, expected) == 0;
    ok = ok && bwt_bip39_validate(words, strlen(words));
    ok = ok && bwt_bip39_recover(words, strlen(words), recovered,
                                sizeof recovered, &recovered_len);
    ok = ok && recovered_len == sizeof entropy &&
               memcmp(entropy, recovered, sizeof entropy) == 0;
    bwt_bip39_clear(entropy, sizeof entropy);
    bwt_bip39_clear(recovered, sizeof recovered);
    bwt_bip39_clear(words, sizeof words);
    return ok;
}

bool bw_wallet_platform_boot_check(bw_wallet_boot *boot) {
    if (boot == NULL) return false;
    memset(boot, 0, sizeof *boot);
    if (initialized || pico_processor_state_is_nonsecure()) return false;

#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
    if (!lock_debug_override() || !bw_boot_policy_prepare() || !bw_wallet_candidate_vectors_ok() ||
        !bw_firmware_candidate_prepare()) return false;
#endif
    /* Snapshot read-only critical flags before ACCESSCTRL locks are applied.
     * This reports boot configuration, not a signature verification performed
     * by this unsigned development image. Never infer it from our logo/self-tests. */
    const uint32_t critical = otp_hw->critical;
    const uint32_t debugen = otp_hw->debugen;
    boot->revision_accepted = rp2350_chip_version() == 3u &&
        rp2350_rom_version() == 4u &&
        (sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS) == 0u;
#if defined(BWT_DEV_FLASH) && BWT_DEV_FLASH == 1
    boot->ram_only = false;
    boot->dev_flash = true;
    /* SDK crt0 copies Secure text/data, but not our custom NS section.
     * Copy its entire zero-padded page while still Secure, before SAU and
     * ACCESSCTRL are locked. No execution from NS flash is enabled. */
    memcpy(__bw_ns_code_start, __bw_ns_code_source, 0x1000u);
    __asm volatile("dsb sy\n\tisb sy" ::: "memory");
    if (memcmp(__bw_ns_code_start, __bw_ns_code_source, 0x1000u) != 0) return false;
#else
    boot->ram_only = true;
#endif
    /* Quiesce any USB controller state left by the RAM loader. No USB stack
     * is linked and this reset is never released by the UI application. */
    reset_block_mask(RESETS_RESET_USBCTRL_BITS);
    boot->usb_disabled = (resets_hw->reset & RESETS_RESET_USBCTRL_BITS) != 0u &&
        (resets_hw->reset_done & RESETS_RESET_USBCTRL_BITS) == 0u;
    boot->boot_status_known = (critical & ~OTP_CRITICAL_BITS) == 0u;
    boot->secure_boot_enabled = boot->boot_status_known &&
        (critical & OTP_CRITICAL_SECURE_BOOT_ENABLE_BITS) != 0u;
    const uint32_t required_disable = OTP_CRITICAL_DEBUG_DISABLE_BITS |
                                     OTP_CRITICAL_SECURE_DEBUG_DISABLE_BITS;
    boot->debug_disabled = boot->boot_status_known &&
        (critical & required_disable) == required_disable &&
        (debugen & OTP_DEBUGEN_BITS) == 0u;
    boot->selftests_ok = bw_wallet_run_tests() == 0 && public_bip39_known_answer();
    if (!boot->revision_accepted || !boot->usb_disabled || !boot->selftests_ok) return false;
    boot->boundary_readback_ok = bw_tz_init();
    if (!boot->boundary_readback_ok) return false;
    boot->benign_probe_ok = bw_tz_benign_probe() == BW_TZ_BENIGN_RESULT;
    boot->boundary_readback_ok = bw_tz_readback_ok();
    initialized = boot->benign_probe_ok && boot->boundary_readback_ok;
    return initialized;
}

bool bw_wallet_platform_boundary_ok(void) {
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
    if (!debug_override_locked() || !bw_boot_policy_boundary_ok() || !bw_wallet_candidate_vectors_ok()) return false;
#endif
#if defined(BWT_NS_USB) && BWT_NS_USB
    return initialized && bw_tz_readback_ok() && bw_ns_usb_boundary_ok();
#else
    return initialized &&
        (resets_hw->reset & RESETS_RESET_USBCTRL_BITS) != 0u &&
        (resets_hw->reset_done & RESETS_RESET_USBCTRL_BITS) == 0u &&
        bw_tz_readback_ok();
#endif
}
