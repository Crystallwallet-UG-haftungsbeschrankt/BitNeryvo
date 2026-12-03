/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschraenkt) - TEDDYSOLUTIONS.
 * Secure UI-only diagnostic scheduling. Public booleans, never wallet material. */
#ifndef BW_WALLET_DIAGNOSTICS_GATE_H
#define BW_WALLET_DIAGNOSTICS_GATE_H
#include "wallet_core.h"

/* Existing TRNG path: at most 8 * 500 ms plus 500 ms initialization and
 * overhead under an intact clock. This is a conservative scheduling budget,
 * not a measured hardware WCET or a change to the wallet timeout. */
#define BW_DIAGNOSTICS_BUDGET_MS 6000u
typedef struct {
    bool local_page, core_ready, session_idle, storage_idle;
    bool usb_idle, signing_idle, secure_core0, boundary_ok;
    uint32_t now_ms, activity_ms;
} bw_diagnostics_gate;

static inline bool bw_diagnostics_gate_allows(const bw_diagnostics_gate *g) {
    return g && g->local_page && g->core_ready && g->session_idle &&
        g->storage_idle && g->usb_idle && g->signing_idle &&
        g->secure_core0 && g->boundary_ok &&
        (uint32_t)(g->now_ms-g->activity_ms) <
            BW_WALLET_SESSION_MS-BW_DIAGNOSTICS_BUDGET_MS;
}
#endif
