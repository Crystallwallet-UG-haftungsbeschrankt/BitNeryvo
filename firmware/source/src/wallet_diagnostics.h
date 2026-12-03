/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#ifndef BW_WALLET_DIAGNOSTICS_H
#define BW_WALLET_DIAGNOSTICS_H
#include <stdbool.h>
#include <stdint.h>
#include "wallet_entropy_metrics.h"

#define BW_DIAGNOSTICS_MAX_DURATION_MS 45000u

typedef enum {
    BW_DIAG_IDLE = 0, BW_DIAG_RUNNING, BW_DIAG_PASS,
    BW_DIAG_FAIL, BW_DIAG_CANCELLED
} bw_diagnostics_state;
typedef enum {
    BW_DIAG_SHA2 = 0, BW_DIAG_HMAC, BW_DIAG_PBKDF2,
    BW_DIAG_DRBG, BW_DIAG_BIP39, BW_DIAG_CONDITIONER,
    BW_DIAG_TRNG, BW_DIAG_COUNT
} bw_diagnostics_test;
/* Values 1..BW_ENTROPY_CONSUMED are the exact acquisition result codes.
 * Keep report-integrity and sample-window failures distinct from hardware. */
#define BW_DIAG_REASON_REPORT 0x100u
#define BW_DIAG_REASON_WINDOW 0x101u
#define BW_DIAG_REASON_KAT 0x102u
typedef struct {
    bw_diagnostics_state state;
    uint32_t completed_mask, failed_mask, hardware_status, blocks;
    uint8_t next_test;
    bw_entropy_metrics metrics;
    uint32_t started_ms, elapsed_ms;
    uint32_t failure_reason;
} bw_diagnostics_report;

/* No qualified physical source profile exists for this build. Function/health
 * PASS is never authorization to claim 256 bits of physical entropy. */
static inline bool bw_diagnostics_entropy_confirmed(const bw_diagnostics_report *r) {
    (void)r;return false;
}

/* Caller enforces secure core0, idle wallet interfaces, and the time budget.
 * start never clears a prior FAIL; the boot owner zero-initializes the report. */
void bw_diagnostics_start(bw_diagnostics_report *report);
void bw_diagnostics_step(bw_diagnostics_report *report);
void bw_diagnostics_cancel(bw_diagnostics_report *report);
const char *bw_diagnostics_failure_text(uint32_t reason);
const char *bw_diagnostics_failure_text_locale(uint32_t reason, bool english);
#endif
