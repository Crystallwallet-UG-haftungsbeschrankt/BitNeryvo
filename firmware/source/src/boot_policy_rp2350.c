/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * No fuse programming: SW_LOCK writes only restrict access until reset.
 * Incompatible with an application-deferred explicit-buy/TBYB OTP commit.
 * The host production profile must validate ROM commit before application entry. */
#include "boot_policy.h"
#include "glitch_guard.h"
#include "pico.h"
#include "pico/runtime_init.h"
#include "hardware/sync.h"
#include "hardware/xip_cache.h"
#include "hardware/structs/qmi.h"
#include "hardware/structs/otp.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/sysinfo.h"
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "pico/bootrom.h"
#include "../../sd-update/auth-platform/bw_journal_rp2350.h"
#endif

#if !BWT_RAM_BOOT_CANDIDATE || !PICO_NO_FLASH || PICO_COPY_TO_RAM || BWT_DEV_FLASH
#error "Partition policy requires the isolated no_flash image"
#endif
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || (BWT_BOOT_POLICY_PRODUCTION != 0 && BWT_BOOT_POLICY_PRODUCTION != 1)
#error "Explicit policy mode required"
#endif
_Static_assert(OTP_CRITICAL_BITS == BW_POLICY_CRITICAL_MASK, "OTP critical ABI changed");
_Static_assert((OTP_CRITICAL_SECURE_BOOT_ENABLE_BITS | OTP_CRITICAL_DEBUG_DISABLE_BITS |
    OTP_CRITICAL_SECURE_DEBUG_DISABLE_BITS) == BW_POLICY_CRITICAL_REQUIRED, "Critical flags changed");
_Static_assert(OTP_DEBUGEN_BITS == BW_POLICY_DEBUG_MASK && OTP_DEBUGEN_LOCK_BITS == BW_POLICY_DEBUG_MASK,
    "Debug override ABI changed");
_Static_assert(QMI_ATRANS0_RESET == BW_POLICY_ATRANS0 &&
    QMI_ATRANS1_RESET == BW_POLICY_ATRANS0 + 0x400u &&
    QMI_ATRANS2_RESET == BW_POLICY_ATRANS0 + 0x800u &&
    QMI_ATRANS3_RESET == BW_POLICY_ATRANS0 + 0xc00u, "Linear mapping ABI changed");
_Static_assert((OTP_SW_LOCK0_NSEC_BITS |
    (OTP_SW_LOCK0_SEC_VALUE_READ_ONLY << OTP_SW_LOCK0_SEC_LSB)) == BW_POLICY_SW_LOCK_REQUIRED,
    "OTP software lock ABI changed");

static bool early_mapping_ready;
static bool policy_ready;
static bool policy_attempted;
static bool policy_failed;

static bool secure_stack_ok(void) {
#if BWT_BOOT_POLICY_PRODUCTION
    extern char __StackBottom, __StackTop;
    uintptr_t limit, stack, control;
    __asm volatile("mrs %0,msplim\nmrs %1,msp\nmrs %2,control"
        : "=r"(limit), "=r"(stack), "=r"(control));
    return limit == (uintptr_t)&__StackBottom && stack >= limit &&
        stack <= (uintptr_t)&__StackTop && (control & 3u) == 0u;
#else
    return true;
#endif
}
static void barriers(void) { __asm volatile("dsb sy\nisb sy" ::: "memory"); }
static bool mapping_ok(void) {
    uint32_t values[4];
    for (unsigned i = 0; i < 4u; ++i) values[i] = qmi_hw->atrans[i];
    return bw_boot_policy_atrans_ok(values);
}

/* Runs before vectors/alarms/main/board/Vault. Code, constants and stack are SRAM;
 * no XIP execution, Flash boot2 copy or arbitrary user-selected map is permitted.
 * This board has Flash, not cached write-back PSRAM: invalidation cannot discard
 * application writes because it occurs before the application starts. */
void bw_boot_policy_early_mapping(void) {
    if (pico_processor_state_is_nonsecure() || sio_hw->cpuid != 0u) return;
    uintptr_t pc = (uintptr_t)bw_boot_policy_early_mapping & ~(uintptr_t)1;
    if (pc < UINT32_C(0x20000000) || pc >= UINT32_C(0x2003a000)) return;
    uint32_t saved = save_and_disable_interrupts();
    barriers();
    for (unsigned i = 0; i < 4u; ++i) qmi_hw->atrans[i] = BW_POLICY_ATRANS0 + i * 0x400u;
    barriers();
    xip_cache_invalidate_all();
    barriers();
    early_mapping_ready = mapping_ok();
    restore_interrupts(saved);
}
PICO_RUNTIME_INIT_FUNC_RUNTIME(bw_boot_policy_early_mapping, "10070");

static bool status_ok(void) {
    const bw_boot_policy_status status = {
        otp_hw->critical, otp_hw->debugen, otp_hw->debugen_lock,
        rp2350_chip_version(), rp2350_rom_version(),
        sysinfo_hw->package_sel & SYSINFO_PACKAGE_SEL_BITS
    };
    return bw_boot_policy_status_ok(&status, BWT_BOOT_POLICY_PRODUCTION != 0);
}

static bool locks_ok(void) {
#if BWT_BOOT_POLICY_PRODUCTION
    for (unsigned i = 0; i < 64u; ++i)
        if (!bw_boot_policy_lock_ok(otp_hw->sw_lock[i])) return false;
#endif
    return true;
}

#if defined(BWT_R5_AB) && BWT_R5_AB
/* Check the supervisor's volatile locks before changing any of our own.
 * The application does not need the journal secret or access to its anchors. */
static bool from_supervisor(void) {
    boot_info_t info;
    const uint32_t required=BOOT_DIAGNOSTIC_IMAGE_DEF_VERIFIED_OK|BOOT_DIAGNOSTIC_IMAGE_LAUNCHED;
    if(otp_hw->sw_lock[BW_JOURNAL_KEY_PAGE]!=15u)return false;
    for(unsigned p=BW_ANCHOR_PAGE_FIRST;p<=BW_ANCHOR_PAGE_LAST;p++)
        if(otp_hw->sw_lock[p]!=15u)return false;
    return rom_get_boot_info(&info) && info.boot_type==BOOT_TYPE_CHAINED_FLAG &&
        (info.partition==2 || info.partition==3) && info.diagnostic_partition_index==BOOT_PARTITION_WINDOW &&
        (info.boot_diagnostic&required)==required && !(info.boot_diagnostic&BOOT_DIAGNOSTIC_IMAGE_CONDITION_FAILURE);
}
#endif
bool bw_boot_policy_prepare(void) {
    if (policy_attempted || policy_failed) { policy_failed = true; policy_ready = false; return false; }
    policy_attempted = true;
    if (pico_processor_state_is_nonsecure() || sio_hw->cpuid != 0u ||
        !early_mapping_ready || !secure_stack_ok() || !mapping_ok() || !status_ok()) goto failed;
#if defined(BWT_R5_AB) && BWT_R5_AB
    if(!from_supervisor())goto failed;
#endif
    if (!bw_glitch_guard_prepare()) goto failed;
#if BWT_BOOT_POLICY_PRODUCTION
    /* SW_LOCK writes are ORed by hardware. Existing stronger restrictions stay.
     * Runtime wallet/Flash operations need no OTP programming. ROM reads remain
     * allowed where provisioning allowed them; reboot restores permanent policy. */
    for (unsigned i = 0; i < 64u; ++i) otp_hw->sw_lock[i] = BW_POLICY_SW_LOCK_REQUIRED;
    barriers();
#endif
    if (!locks_ok() || !bw_glitch_guard_boundary_ok()) goto failed;
    policy_ready = true;
    return true;
failed:
    policy_failed = true;
    policy_ready = false;
    return false;
}

bool bw_boot_policy_boundary_ok(void) {
    if (policy_failed || !policy_ready) return false;
    if (pico_processor_state_is_nonsecure() || sio_hw->cpuid != 0u ||
        !early_mapping_ready || !secure_stack_ok() || !mapping_ok() || !status_ok() ||
        !locks_ok() || !bw_glitch_guard_boundary_ok()) {
        policy_failed = true;
        policy_ready = false;
        return false;
    }
    return true;
}
