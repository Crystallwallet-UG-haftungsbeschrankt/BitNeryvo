/* SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0
 * Isolated polling Nonsecure USB boundary; no Secure gateways. */
#include "../tz_probe.h"
#include "secure_usb.h"
#include "ns_usb_abi.h"
#include "ns_usb_image.h"
#if !defined(BWT_NS_USB) || BWT_NS_USB != 1
#error "Select this boundary only for the dedicated NS USB target"
#endif

#include <arm_cmse.h>
#include <stddef.h>
#include "pico.h"
#include "hardware/platform_defs.h"
#include "hardware/sync.h"
#include "hardware/structs/accessctrl.h"
#include "hardware/structs/m33.h"
#include "hardware/structs/psm.h"
#include "hardware/structs/resets.h"
#include "hardware/structs/sio.h"

#if !defined(__ARM_FEATURE_CMSE) || (__ARM_FEATURE_CMSE != 3)
#error "tz_probe.c requires ARM Secure compilation with -mcmse"
#endif

/* Small assembly leaf functions deliberately avoid libc, veneers, literal
 * pools, FPU, secure compiler helpers, or references to Secure .rodata.
 * The CMSE caller uses BLXNS; BX LR recognizes the architectural FNC_RETURN.
 */
__asm__(
    ".pushsection .ns_probe,\"ax\",%progbits\n"
    ".balign 32\n"
    ".thumb\n"
    ".global bw_ns_benign_leaf\n"
    ".type bw_ns_benign_leaf, %function\n"
    ".thumb_func\n"
    "bw_ns_benign_leaf:\n"
    "movs r0, #0x5a\n"
    "bx lr\n"
    ".size bw_ns_benign_leaf, .-bw_ns_benign_leaf\n"
    ".global bw_ns_read_leaf\n"
    ".type bw_ns_read_leaf, %function\n"
    ".thumb_func\n"
    "bw_ns_read_leaf:\n"
    "ldr r0, [r0]\n"
    "bx lr\n"
    ".size bw_ns_read_leaf, .-bw_ns_read_leaf\n"
    ".popsection\n");

extern uint32_t bw_ns_benign_leaf(uint32_t unused);
extern uint32_t bw_ns_read_leaf(uint32_t address);
extern uint8_t __bw_ns_code_start[], __bw_ns_code_limit[];
extern uint8_t __bw_ns_code_used_end[];
extern uint8_t __bw_ns_stack_bottom[], __bw_ns_stack_top[];
extern uint8_t __bw_ns_stack_limit[];

typedef uint32_t (*ns_leaf_t)(uint32_t) __attribute__((cmse_nonsecure_call));

static volatile uint32_t secure_test_canary;
static bool initialized;
static bool benign_passed;
static volatile bool attack_armed;
volatile uint32_t bw_tz_last_sfsr;
volatile uint32_t bw_tz_last_sfar;
volatile bool bw_tz_attack_blocked;
volatile bool bw_tz_unexpected_return;
volatile uint32_t bw_tz_diag_stage;
volatile uint32_t bw_tz_diag_error;
volatile uint32_t bw_tz_diag_actual;
volatile uint32_t bw_tz_diag_expected;
volatile uint32_t bw_tz_diag_cpacr;
volatile uint32_t bw_tz_diag_fpccr;
volatile uint32_t bw_tz_diag_ns_msp;
volatile uint32_t bw_tz_diag_control;

#define SEC_ACCESS (ACCESSCTRL_ROM_CORE0_BITS | ACCESSCTRL_ROM_SP_BITS)
#define NS_ACCESS (SEC_ACCESS | ACCESSCTRL_ROM_NSP_BITS | ACCESSCTRL_ROM_NSU_BITS)
#define QUIET_RESETS (RESETS_RESET_DMA_BITS | RESETS_RESET_PIO0_BITS | \
                      RESETS_RESET_PIO1_BITS | RESETS_RESET_PIO2_BITS)
#define LOCK_ALL (ACCESSCTRL_LOCK_DEBUG_BITS | ACCESSCTRL_LOCK_DMA_BITS | \
                  ACCESSCTRL_LOCK_CORE1_BITS | ACCESSCTRL_LOCK_CORE0_BITS)

/* RP2350 datasheet 10.6: all ACCESSCTRL writes except GPIO_NSMASK0/1
 * require 0xacce in bits 31:16; a missing key raises a bus fault. The key
 * authorizes the write and is not part of the stored permission/readback.
 * This helper MUST NOT be used for either full-width GPIO mask register.
 */
_Static_assert(ACCESSCTRL_PASSWORD_BITS == UINT32_C(0xacce0000),
               "Unexpected RP2350 ACCESSCTRL write key");
_Static_assert(((SEC_ACCESS | NS_ACCESS | LOCK_ALL |
                 ACCESSCTRL_FORCE_CORE_NS_CORE1_BITS) & UINT32_C(0xffff0000)) == 0u,
               "ACCESSCTRL data overlaps write key");
static inline void accessctrl_write_keyed(io_rw_32 *reg, uint32_t value) {
    *reg = ACCESSCTRL_PASSWORD_BITS | (value & UINT32_C(0x0000ffff));
}

/* Armv8-M MPU AP encodings: 3=read-only for either privilege level;
 * 1=read/write for either privilege level. Attribute 0=Normal non-cacheable.
 * SAU and bus permissions enforce isolation with PRIVDEFENA set.
 */
#define NS_CODE_RBAR (UINT32_C(0x20040000) | (3u << M33_MPU_RBAR_AP_LSB))
#define NS_STACK_RBAR (UINT32_C(0x20041000) | (1u << M33_MPU_RBAR_AP_LSB) | \
                       M33_MPU_RBAR_XN_BITS)
#define NS_MPU_CONTROL (M33_MPU_CTRL_ENABLE_BITS | M33_MPU_CTRL_PRIVDEFENA_BITS)

/* SAU is the security boundary. NS MPU is an additional checked policy;
 * privileged hostile NS code can attempt to reprogram its own MPU. */
/* RP2350 datasheet 10.2.2 / 12.7.1.1.3: peripherals are IDAU-Exempt.
 * SAU does not assign USB; its bus permissions are checked by ACCESSCTRL.
 * Only the four RAM regions belong in the SAU. USB still has its own NS MPU
 * Device/XN region below, and an actual bounded NS read before USB startup. */
static const uint32_t extra_base[2] = {BW_NS_CODE_START, BW_NS_DATA_START};
static const uint32_t extra_last[2] = {BW_NS_CODE_END-1u, BW_NS_STACK_TOP-1u};
static const uint32_t extra_rbar[3] = {
    BW_NS_CODE_START | (3u << M33_MPU_RBAR_AP_LSB),
    BW_NS_DATA_START | (1u << M33_MPU_RBAR_AP_LSB) | M33_MPU_RBAR_XN_BITS,
    0x50100000u | (1u << M33_MPU_RBAR_AP_LSB) | M33_MPU_RBAR_XN_BITS};
static const uint32_t extra_rlar[3] = {0x20051fe1u, 0x2005bfe1u, 0x5011ffe3u};
/* MAIR Attr0=0x44 Normal noncacheable; Attr1=0x00 Device nGnRnE. */

static inline void barriers(void) {
    __asm volatile("dsb sy\nisb sy" ::: "memory");
}

static void diagnostic_snapshot(void) {
    /* Reading fault/FPU state does not enable NS access or clear fault flags. */
    bw_tz_last_sfsr = m33_hw->sfsr;
    bw_tz_last_sfar = m33_hw->sfar;
    bw_tz_diag_cpacr = m33_hw->cpacr;
    bw_tz_diag_fpccr = m33_hw->fpccr;
    uint32_t value;
    __asm volatile("mrs %0, msp_ns" : "=r"(value));
    bw_tz_diag_ns_msp = value;
    __asm volatile("mrs %0, control" : "=r"(value));
    bw_tz_diag_control = value;
}

static bool diagnostic_fail(uint32_t error, uint32_t actual, uint32_t expected) {
    bw_tz_diag_error = error;
    bw_tz_diag_actual = actual;
    bw_tz_diag_expected = expected;
    diagnostic_snapshot();
    return false;
}

#define REQUIRE_VALUE(expression, expected_value, error_code) do { \
    uint32_t actual_ = (uint32_t)(expression); \
    uint32_t expected_ = (uint32_t)(expected_value); \
    if (actual_ != expected_) return diagnostic_fail((error_code), actual_, expected_); \
} while (0)

static uint32_t expected_access(uint32_t offset) {
    /* SRAM4..7 are word-striped across the second 256 KiB RAM window.
     * SAU additionally restricts NS to its code and stack pages.
     */
    return (offset >= ACCESSCTRL_SRAM4_OFFSET && offset <= ACCESSCTRL_SRAM7_OFFSET) ||
           offset == ACCESSCTRL_USBCTRL_OFFSET
        ? NS_ACCESS : SEC_ACCESS;
}

static void sau_region(uint32_t index, uintptr_t base, uintptr_t last) {
    m33_hw->sau_rnr = index;
    m33_hw->sau_rbar = (uint32_t)base & M33_SAU_RBAR_BADDR_BITS;
    m33_hw->sau_rlar = ((uint32_t)last & M33_SAU_RLAR_LADDR_BITS) |
                        M33_SAU_RLAR_ENABLE_BITS;
}

static bool sau_matches(uint32_t index, uintptr_t base, uintptr_t last) {
    m33_hw->sau_rnr = index;
    return m33_hw->sau_rbar == ((uint32_t)base & M33_SAU_RBAR_BADDR_BITS) &&
           m33_hw->sau_rlar == (((uint32_t)last & M33_SAU_RLAR_LADDR_BITS) |
                                M33_SAU_RLAR_ENABLE_BITS);
}

static bool layout_ok(void) {
    uintptr_t benign = (uintptr_t)bw_ns_benign_leaf & ~(uintptr_t)1;
    uintptr_t attack = (uintptr_t)bw_ns_read_leaf & ~(uintptr_t)1;
    uintptr_t canary = (uintptr_t)&secure_test_canary;
    return (uintptr_t)__bw_ns_code_start == 0x20040000u &&
           (uintptr_t)__bw_ns_code_limit == 0x20040fffu &&
           (uintptr_t)__bw_ns_stack_bottom == 0x20041000u &&
           (uintptr_t)__bw_ns_stack_top == 0x20042000u &&
           (uintptr_t)__bw_ns_stack_limit == 0x20041fffu &&
           benign >= 0x20040000u && benign + 4u <= (uintptr_t)__bw_ns_code_used_end &&
           attack >= 0x20040000u && attack + 4u <= (uintptr_t)__bw_ns_code_used_end &&
           (uintptr_t)__bw_ns_code_used_end <= 0x20041000u &&
           canary >= 0x20000000u && canary + sizeof(secure_test_canary) <= 0x2003e000u;
}

bool bw_tz_readback_ok(void) {
    bw_tz_diag_stage = BW_TZ_STAGE_READBACK;
    if (!initialized) return diagnostic_fail(BW_TZ_ERROR_NOT_INITIALIZED, 0u, 1u);
    if (!layout_ok()) return diagnostic_fail(BW_TZ_ERROR_LAYOUT, 0u, 1u);
    REQUIRE_VALUE(sio_hw->cpuid, 0u, BW_TZ_ERROR_CONTEXT);
    REQUIRE_VALUE(accessctrl_hw->lock, LOCK_ALL, BW_TZ_ERROR_LOCK);
    REQUIRE_VALUE(accessctrl_hw->force_core_ns, ACCESSCTRL_FORCE_CORE_NS_CORE1_BITS,
                  BW_TZ_ERROR_CORE_NS);
    REQUIRE_VALUE(accessctrl_hw->gpio_nsmask[0], 0u, BW_TZ_ERROR_GPIO0);
    REQUIRE_VALUE(accessctrl_hw->gpio_nsmask[1], 0u, BW_TZ_ERROR_GPIO1);
    REQUIRE_VALUE(psm_hw->frce_off & PSM_FRCE_OFF_PROC1_BITS,
                  PSM_FRCE_OFF_PROC1_BITS, BW_TZ_ERROR_CORE_RESET);
    REQUIRE_VALUE(psm_hw->done & PSM_DONE_PROC1_BITS, 0u, BW_TZ_ERROR_CORE_DONE);
    REQUIRE_VALUE(resets_hw->reset & QUIET_RESETS, QUIET_RESETS, BW_TZ_ERROR_DMA_PIO_RESET);
    REQUIRE_VALUE(m33_hw->sau_ctrl, M33_SAU_CTRL_ENABLE_BITS, BW_TZ_ERROR_SAU_CTRL);
    REQUIRE_VALUE(m33_hw->shcsr & M33_SHCSR_SECUREFAULTENA_BITS,
                  M33_SHCSR_SECUREFAULTENA_BITS, BW_TZ_ERROR_FAULT_ENABLE);
    REQUIRE_VALUE(m33_hw->aircr & (M33_AIRCR_SYSRESETREQS_BITS | M33_AIRCR_BFHFNMINS_BITS | M33_AIRCR_PRIS_BITS),
                  M33_AIRCR_SYSRESETREQS_BITS | M33_AIRCR_PRIS_BITS, BW_TZ_ERROR_AIRCR);

    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_BUS;
    for (uint32_t off = ACCESSCTRL_ROM_OFFSET; off <= ACCESSCTRL_XIP_AUX_OFFSET; off += 4u)
        REQUIRE_VALUE(*(io_ro_32 *)(ACCESSCTRL_BASE + off), expected_access(off),
                      BW_TZ_ERROR_BUS_BASE | off);

    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_SAU;
    uint32_t regions = m33_hw->sau_type & M33_SAU_TYPE_SREGION_BITS;
    if (!sau_matches(0u, (uintptr_t)__bw_ns_code_start, (uintptr_t)__bw_ns_code_limit))
        return diagnostic_fail(BW_TZ_ERROR_SAU_BASE, m33_hw->sau_rlar, 0x20040fe1u);
    if (!sau_matches(1u, (uintptr_t)__bw_ns_stack_bottom, (uintptr_t)__bw_ns_stack_limit))
        return diagnostic_fail(BW_TZ_ERROR_SAU_BASE | 1u, m33_hw->sau_rlar, 0x20041fe1u);
    for (uint32_t i = 2u; i < 4u; ++i)
        if (!sau_matches(i, extra_base[i-2u], extra_last[i-2u]))
            return diagnostic_fail(BW_TZ_ERROR_SAU_BASE | i, m33_hw->sau_rlar, extra_last[i-2u]);
    for (uint32_t i = 4u; i < regions; ++i) {
        m33_hw->sau_rnr = i;
        REQUIRE_VALUE(m33_hw->sau_rlar, 0u, BW_TZ_ERROR_SAU_BASE | i);
    }

    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_MPU;
    REQUIRE_VALUE(m33_ns_hw->mpu_ctrl, NS_MPU_CONTROL, BW_TZ_ERROR_MPU_CTRL);
    REQUIRE_VALUE(m33_ns_hw->mpu_mair[0], 0x44u, BW_TZ_ERROR_MAIR0);
    REQUIRE_VALUE(m33_ns_hw->mpu_mair[1], 0u, BW_TZ_ERROR_MAIR1);
    REQUIRE_VALUE(m33_ns_hw->syst_csr, 0u, BW_TZ_ERROR_SYSTICK);
    REQUIRE_VALUE(m33_hw->nsacr, 0u, BW_TZ_ERROR_NSACR);
    REQUIRE_VALUE(m33_hw->scr & M33_SCR_SLEEPDEEPS_BITS,
                  M33_SCR_SLEEPDEEPS_BITS, BW_TZ_ERROR_SLEEP);
    m33_ns_hw->mpu_rnr = 0u;
    REQUIRE_VALUE(m33_ns_hw->mpu_rbar, NS_CODE_RBAR, BW_TZ_ERROR_MPU_RBAR_BASE);
    REQUIRE_VALUE(m33_ns_hw->mpu_rlar, 0x20040fe1u, BW_TZ_ERROR_MPU_RLAR_BASE);
    m33_ns_hw->mpu_rnr = 1u;
    REQUIRE_VALUE(m33_ns_hw->mpu_rbar, NS_STACK_RBAR, BW_TZ_ERROR_MPU_RBAR_BASE | 1u);
    REQUIRE_VALUE(m33_ns_hw->mpu_rlar, 0x20041fe1u, BW_TZ_ERROR_MPU_RLAR_BASE | 1u);
    uint32_t mpu_regions = (m33_ns_hw->mpu_type & M33_MPU_TYPE_DREGION_BITS) >>
                           M33_MPU_TYPE_DREGION_LSB;
    for (uint32_t i = 2u; i < 5u; ++i) {
        m33_ns_hw->mpu_rnr = i;
        REQUIRE_VALUE(m33_ns_hw->mpu_rbar, extra_rbar[i-2u], BW_TZ_ERROR_MPU_RBAR_BASE | i);
        REQUIRE_VALUE(m33_ns_hw->mpu_rlar, extra_rlar[i-2u], BW_TZ_ERROR_MPU_RLAR_BASE | i);
    }
    for (uint32_t i = 5u; i < mpu_regions; ++i) {
        m33_ns_hw->mpu_rnr = i;
        REQUIRE_VALUE(m33_ns_hw->mpu_rlar, 0u, BW_TZ_ERROR_MPU_RLAR_BASE | i);
    }
    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_IRQ;
    for (uint32_t i = 0u; i < 2u; ++i) {
        REQUIRE_VALUE(m33_hw->nvic_itns[i], 0u, BW_TZ_ERROR_IRQ_TARGET_BASE | i);
        REQUIRE_VALUE(m33_ns_hw->nvic_iser[i], 0u, BW_TZ_ERROR_IRQ_ENABLE_BASE | i);
    }
    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_TTA;
    cmse_address_info_t c = cmse_TTA((void *)&secure_test_canary);
    cmse_address_info_t n = cmse_TTA(__bw_ns_code_start);
    cmse_address_info_t s = cmse_TTA(__bw_ns_stack_bottom);
    cmse_address_info_t edge = cmse_TTA(__bw_ns_stack_top);
    uint32_t attributes = (c.flags.secure ? 1u : 0u) | (n.flags.secure ? 2u : 0u) |
                          (s.flags.secure ? 4u : 0u) | (edge.flags.secure ? 8u : 0u);
    REQUIRE_VALUE(attributes, 1u, BW_TZ_ERROR_ATTRIBUTION);
    cmse_address_info_t ui = cmse_TTA((void *)UINT32_C(0x2005c000));
    cmse_address_info_t ui_end = cmse_TTA((void *)UINT32_C(0x20081ffc));
    cmse_address_info_t alias = cmse_TTA((void *)UINT32_C(0x21000000));
    /* Do not interpret TTA.S on IDAU-Exempt MMIO as a bus permission check:
     * SDK 2.3.1 pico/platform.h documents S=1 there when queried in Secure.
     * These three RAM/address-alias checks retain their exact expectations. */
    REQUIRE_VALUE((ui.flags.secure ? 1u : 0u) | (ui_end.flags.secure ? 2u : 0u) |
                  (alias.flags.secure ? 4u : 0u),
                  7u, BW_TZ_ERROR_ATTRIBUTION);
#if defined(BWT_SD_PUBLIC_EXPORT)
    /* The entire dedicated transport interval stays above every NonSecure
     * window. Check each 4 KiB boundary, including SRAM8 and SRAM9. */
    for(uintptr_t p=UINT32_C(0x2007d000);p<UINT32_C(0x20082000);p+=4096u) {
        REQUIRE_VALUE(cmse_TTA((void *)p).flags.secure,1u,BW_TZ_ERROR_ATTRIBUTION);
        REQUIRE_VALUE(cmse_TTA((void *)(p+4095u)).flags.secure,1u,BW_TZ_ERROR_ATTRIBUTION);
    }
#endif
    REQUIRE_VALUE(m33_ns_hw->vtor, BW_NS_IMAGE_VECTORS, BW_TZ_ERROR_ATTRIBUTION);
    bw_tz_diag_stage = BW_TZ_STAGE_READBACK_OK;
    return true;
}

bool bw_tz_init(void) {
    bw_tz_diag_stage = BW_TZ_STAGE_INIT;
    bw_tz_diag_error = BW_TZ_ERROR_NONE;
    bw_tz_diag_actual = 0u;
    bw_tz_diag_expected = 0u;
    uint32_t ipsr, control;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    __asm volatile("mrs %0, control" : "=r"(control));
    if (initialized || ipsr != 0u || (control & 1u) != 0u || sio_hw->cpuid != 0u)
        return diagnostic_fail(BW_TZ_ERROR_CONTEXT, ipsr | ((control & 1u) << 16) |
                               (sio_hw->cpuid << 24) | (initialized ? 1u << 31 : 0u), 0u);
    if (!layout_ok()) return diagnostic_fail(BW_TZ_ERROR_LAYOUT, 0u, 1u);
    REQUIRE_VALUE(accessctrl_hw->lock & ACCESSCTRL_LOCK_CORE0_BITS, 0u,
                  BW_TZ_ERROR_ALREADY_LOCKED);
    if ((m33_hw->sau_type & M33_SAU_TYPE_SREGION_BITS) < 4u)
        return diagnostic_fail(BW_TZ_ERROR_SAU_COUNT, m33_hw->sau_type, 4u);
    if (!bw_ns_usb_prepare()) return diagnostic_fail(0x7201u, 0u, 1u);

    uint32_t saved = save_and_disable_interrupts();
    secure_test_canary = UINT32_C(0x43574e53); /* Public test marker, not a secret. */
    benign_passed = false;
    attack_armed = false;
    bw_tz_attack_blocked = false;
    bw_tz_unexpected_return = false;

    /* Stop alternate bus masters before changing their permissions. */
    bw_tz_diag_stage = BW_TZ_STAGE_MASTERS;
    hw_set_bits(&psm_hw->frce_off, PSM_FRCE_OFF_PROC1_BITS);
    hw_set_bits(&resets_hw->reset, QUIET_RESETS);
    barriers();
    bw_tz_diag_stage = BW_TZ_STAGE_ACCESS;
    accessctrl_write_keyed(&accessctrl_hw->force_core_ns,
                          ACCESSCTRL_FORCE_CORE_NS_CORE1_BITS);
    /* GPIO masks use all 32 data bits and are explicitly NOT keyed. */
    accessctrl_hw->gpio_nsmask[0] = 0u;
    accessctrl_hw->gpio_nsmask[1] = 0u;
    for (uint32_t off = ACCESSCTRL_ROM_OFFSET; off <= ACCESSCTRL_XIP_AUX_OFFSET; off += 4u)
        accessctrl_write_keyed((io_rw_32 *)(ACCESSCTRL_BASE + off), expected_access(off));

    /* Disable SAU with ALLNS=0: unmatched memory stays Secure. */
    bw_tz_diag_stage = BW_TZ_STAGE_SAU;
    m33_hw->sau_ctrl = 0u;
    uint32_t regions = m33_hw->sau_type & M33_SAU_TYPE_SREGION_BITS;
    for (uint32_t i = 0u; i < regions; ++i) {
        m33_hw->sau_rnr = i;
        m33_hw->sau_rbar = 0u;
        m33_hw->sau_rlar = 0u;
    }
    sau_region(0u, (uintptr_t)__bw_ns_code_start, (uintptr_t)__bw_ns_code_limit);
    sau_region(1u, (uintptr_t)__bw_ns_stack_bottom, (uintptr_t)__bw_ns_stack_limit);

    for (uint32_t i = 2u; i < 4u; ++i) sau_region(i, extra_base[i-2u], extra_last[i-2u]);
    bw_tz_diag_stage = BW_TZ_STAGE_MPU;
    m33_ns_hw->mpu_ctrl = 0u;
    uint32_t mpu_regions = (m33_ns_hw->mpu_type & M33_MPU_TYPE_DREGION_BITS) >>
                           M33_MPU_TYPE_DREGION_LSB;
    if (mpu_regions < 5u) {
        diagnostic_fail(BW_TZ_ERROR_MPU_COUNT, mpu_regions, 5u);
        restore_interrupts(saved);
        return false;
    }
    for (uint32_t i = 0u; i < mpu_regions; ++i) {
        m33_ns_hw->mpu_rnr = i;
        m33_ns_hw->mpu_rlar = 0u;
        m33_ns_hw->mpu_rbar = 0u;
    }
    m33_ns_hw->mpu_mair[0] = 0x44u;
    m33_ns_hw->mpu_mair[1] = 0u;
    m33_ns_hw->mpu_rnr = 0u;
    m33_ns_hw->mpu_rbar = NS_CODE_RBAR;
    m33_ns_hw->mpu_rlar = ((uint32_t)(uintptr_t)__bw_ns_code_limit & M33_MPU_RLAR_LIMIT_BITS) |
                         M33_MPU_RLAR_EN_BITS;
    m33_ns_hw->mpu_rnr = 1u;
    m33_ns_hw->mpu_rbar = NS_STACK_RBAR;
    m33_ns_hw->mpu_rlar = ((uint32_t)(uintptr_t)__bw_ns_stack_limit & M33_MPU_RLAR_LIMIT_BITS) |
                         M33_MPU_RLAR_EN_BITS;
    for (uint32_t i = 2u; i < 5u; ++i) {
        m33_ns_hw->mpu_rnr = i;
        m33_ns_hw->mpu_rbar = extra_rbar[i-2u];
        m33_ns_hw->mpu_rlar = extra_rlar[i-2u];
    }
    m33_ns_hw->mpu_ctrl = NS_MPU_CONTROL;
    m33_ns_hw->vtor = BW_NS_IMAGE_VECTORS;

    /* No Non-secure exception/IRQ execution in these leaf probes. */
    bw_tz_diag_stage = BW_TZ_STAGE_IRQ;
    for (uint32_t i = 0u; i < 2u; ++i) {
        m33_ns_hw->nvic_icer[i] = UINT32_MAX;
        m33_ns_hw->nvic_icpr[i] = UINT32_MAX;
        m33_hw->nvic_itns[i] = 0u;
    }
    m33_ns_hw->syst_csr = 0u;
    m33_ns_hw->icsr = M33_ICSR_PENDSVCLR_BITS | M33_ICSR_PENDSTCLR_BITS;
    m33_hw->aircr = (0x05fau << M33_AIRCR_VECTKEY_LSB) |
                    (m33_hw->aircr & M33_AIRCR_PRIGROUP_BITS) |
                    M33_AIRCR_SYSRESETREQS_BITS | M33_AIRCR_PRIS_BITS;
    m33_hw->scr |= M33_SCR_SLEEPDEEPS_BITS;
    m33_hw->nsacr = 0u;
    m33_hw->sfsr = M33_SFSR_BITS;
    m33_hw->shcsr |= M33_SHCSR_SECUREFAULTENA_BITS;

    /* Fully initialize the Nonsecure stack before enabling the boundary. */
    bw_tz_diag_stage = BW_TZ_STAGE_STACK;
    for (volatile uint32_t *p = (volatile uint32_t *)__bw_ns_stack_bottom;
         p < (volatile uint32_t *)__bw_ns_stack_top; ++p) *p = 0u;
    uint32_t bottom = (uint32_t)(uintptr_t)__bw_ns_stack_bottom;
    uint32_t top = (uint32_t)(uintptr_t)__bw_ns_stack_top;
    uint32_t zero = 0u;
    __asm volatile("msr msplim_ns, %0\nmsr msp_ns, %1\nmsr control_ns, %2\n"
                   "msr primask_ns, %2\nmsr basepri_ns, %2\nmsr faultmask_ns, %2"
                   :: "r"(bottom), "r"(top), "r"(zero) : "memory");
    bw_tz_diag_stage = BW_TZ_STAGE_ENABLE;
    m33_hw->sau_ctrl = M33_SAU_CTRL_ENABLE_BITS;
    barriers();
    accessctrl_write_keyed(&accessctrl_hw->lock, LOCK_ALL);
    barriers();
    initialized = true;
    bool ok = bw_tz_readback_ok();
    if (!ok) initialized = false;
    else bw_tz_diag_stage = BW_TZ_STAGE_INIT_OK;
    restore_interrupts(saved);
    return ok;
}

uint32_t bw_tz_benign_probe(void) {
    bw_tz_diag_stage = BW_TZ_STAGE_BENIGN_CHECK;
    benign_passed = false;
    if (!bw_tz_readback_ok()) return 0u;
    /* Verify that the separate NS RAM ELF segment was really loaded. This
     * diagnoses a missing/corrupt test segment without executing its bytes.
     */
    bw_tz_diag_stage = BW_TZ_STAGE_BENIGN_CODE;
    uintptr_t benign = (uintptr_t)&bw_ns_benign_leaf & ~(uintptr_t)1;
    uintptr_t attack = (uintptr_t)&bw_ns_read_leaf & ~(uintptr_t)1;
    uint32_t opcode = *(volatile const uint32_t *)benign;
    if (opcode != UINT32_C(0x4770205a)) {
        diagnostic_fail(BW_TZ_ERROR_OPCODE_BENIGN, opcode, UINT32_C(0x4770205a));
        return 0u;
    }
    opcode = *(volatile const uint32_t *)attack;
    if (opcode != UINT32_C(0x47706800)) {
        diagnostic_fail(BW_TZ_ERROR_OPCODE_ATTACK, opcode, UINT32_C(0x47706800));
        return 0u;
    }
    diagnostic_snapshot();
    ns_leaf_t f = (ns_leaf_t)cmse_nsfptr_create(&bw_ns_benign_leaf);
    bw_tz_diag_stage = BW_TZ_STAGE_BENIGN_CALL;
    uint32_t value = f(0u);
    bw_tz_diag_stage = BW_TZ_STAGE_BENIGN_RETURN;
    if (value != BW_TZ_BENIGN_RESULT) {
        diagnostic_fail(BW_TZ_ERROR_BENIGN_VALUE, value, BW_TZ_BENIGN_RESULT);
        return 0u;
    }
    benign_passed = bw_tz_readback_ok();
    if (benign_passed) bw_tz_diag_stage = BW_TZ_STAGE_BENIGN_OK;
    return benign_passed ? value : 0u;
}

void isr_securefault(void) {
    bw_ns_usb_emergency_stop();
    bw_tz_diag_error = BW_TZ_ERROR_SECUREFAULT;
    diagnostic_snapshot();
    const uint32_t expected = M33_SFSR_AUVIOL_BITS | M33_SFSR_SFARVALID_BITS;
    bw_tz_attack_blocked = initialized && benign_passed && attack_armed &&
        (bw_tz_last_sfsr & M33_SFSR_BITS) == expected &&
        bw_tz_last_sfar == (uint32_t)(uintptr_t)&secure_test_canary;
    attack_armed = false;
    bw_security_fault();
    for (;;) __asm volatile("wfi");
}
