/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * RP2350 datasheet 10.9; SDK register ABI is asserted below. */
#include "glitch_guard.h"
#include "pico.h"
#include "hardware/sync.h"
#include "hardware/structs/glitch_detector.h"
#include "hardware/structs/otp.h"
#include "hardware/structs/powman.h"
#include "hardware/structs/sio.h"
#if !PICO_RP2350 || defined(__riscv) || !BWT_RAM_BOOT_CANDIDATE || !PICO_NO_FLASH || PICO_COPY_TO_RAM || BWT_DEV_FLASH
#error "Glitch guard requires the isolated Secure ARM RP2350 SRAM image"
#endif
_Static_assert(GLITCH_DETECTOR_ARM_VALUE_NO == BW_GLITCH_ARM_NO &&
    GLITCH_DETECTOR_ARM_VALUE_YES == 0u && GLITCH_DETECTOR_DISARM_VALUE_NO == 0u &&
    GLITCH_DETECTOR_SENSITIVITY_RESET == 0u && GLITCH_DETECTOR_LOCK_RESET == 0u &&
    GLITCH_DETECTOR_LOCK_BITS == 0xffu && GLITCH_DETECTOR_TRIG_STATUS_BITS == 15u,
    "Glitch register ABI changed");
_Static_assert(POWMAN_LPOSC_RESET == BW_GLITCH_LPOSC_DEFAULT &&
    OTP_CRITICAL_GLITCH_DETECTOR_ENABLE_BITS == 0x10u &&
    OTP_CRITICAL_GLITCH_DETECTOR_SENS_BITS == 0x60u,
    "Glitch baseline ABI changed");

static bw_glitch_state guard;
static bool context_ok(void) {
    return !pico_processor_state_is_nonsecure() && sio_hw->cpuid == 0u;
}
static void barriers(void) { __asm volatile("dsb sy\nisb sy" ::: "memory"); }
static bool read_snapshot(void *context, bw_glitch_snapshot *s) {
    (void)context;
    if (!context_ok()) return false;
    barriers();
    s->critical = otp_hw->critical;
    s->arm = glitch_detector_hw->arm;
    s->disarm = glitch_detector_hw->disarm;
    s->sensitivity = glitch_detector_hw->sensitivity;
    s->lock = glitch_detector_hw->lock;
    s->trig_status = glitch_detector_hw->trig_status;
    s->lposc = powman_hw->lposc;
    barriers();
    return true;
}
static bool write_register(void *context, bw_glitch_register reg, uint32_t value) {
    (void)context;
    if (!context_ok()) return false;
    switch (reg) {
    case BW_GLITCH_WRITE_DISARM: glitch_detector_hw->disarm = value; break;
    case BW_GLITCH_WRITE_SENSITIVITY: glitch_detector_hw->sensitivity = value; break;
    case BW_GLITCH_WRITE_ARM: glitch_detector_hw->arm = value; break;
    case BW_GLITCH_WRITE_LOCK: glitch_detector_hw->lock = value; break;
    default: return false;
    }
    barriers();
    return true;
}
static const bw_glitch_io io = {0, read_snapshot, write_register};
bool bw_glitch_guard_prepare(void) {
    if (!context_ok()) { guard.phase = BW_GLITCH_FAILED; return false; }
    uint32_t saved = save_and_disable_interrupts();
    bool ok = bw_glitch_prepare(&guard, &io);
    restore_interrupts(saved);
    return ok;
}
bool bw_glitch_guard_boundary_ok(void) {
    return bw_glitch_boundary(&guard, &io);
}
