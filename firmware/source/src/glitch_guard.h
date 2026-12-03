/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS */
#ifndef BW_GLITCH_GUARD_H
#define BW_GLITCH_GUARD_H
#include <stdbool.h>
#include <stdint.h>

/* Volatile runtime protection only. The boot window before prepare remains
 * unprotected; no OTP, sensitivity increase, trigger forcing or reset proof.
 * Sensitivity zero and LPOSC reset configuration match the separate lab run.
 * The LPOSC readback is a configuration check, not an oscillator measurement. */
#define BW_GLITCH_ARM_NO UINT32_C(0x5bad)
#define BW_GLITCH_LPOSC_DEFAULT UINT32_C(0x203)
typedef struct {
    uint32_t critical, arm, disarm, sensitivity, lock, trig_status, lposc;
} bw_glitch_snapshot;
typedef enum {
    BW_GLITCH_COLD = 0, BW_GLITCH_PREPARING, BW_GLITCH_READY, BW_GLITCH_FAILED
} bw_glitch_phase;
typedef struct { bw_glitch_phase phase; uint32_t critical; } bw_glitch_state;
typedef enum {
    BW_GLITCH_WRITE_DISARM, BW_GLITCH_WRITE_SENSITIVITY,
    BW_GLITCH_WRITE_ARM, BW_GLITCH_WRITE_LOCK
} bw_glitch_register;
typedef struct {
    void *context;
    /* read/write must reject any non-Secure/Core0 execution before MMIO. */
    bool (*read)(void *context, bw_glitch_snapshot *snapshot);
    bool (*write)(void *context, bw_glitch_register reg, uint32_t value);
} bw_glitch_io;

/* Pure bounded state machine, shared by target adapter and synthetic tests.
 * No reset/retry API: a failed/repeated prepare is terminal for this boot. */
bool bw_glitch_prepare(bw_glitch_state *state, const bw_glitch_io *io);
bool bw_glitch_boundary(bw_glitch_state *state, const bw_glitch_io *io);
/* Secure RP2350 adapter; readbacks only after preparation. */
bool bw_glitch_guard_prepare(void);
bool bw_glitch_guard_boundary_ok(void);
#endif
