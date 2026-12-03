#ifndef BW_WALLET_ENTROPY_RP2350_H
#define BW_WALLET_ENTROPY_RP2350_H
#include "wallet_entropy.h"
#include "wallet_entropy_metrics.h"
/* Secure core0 only; no simultaneous pico_rand/other TRNG consumer.
 * Any acquisition failure is sticky until reset. No automatic health retries.
 * No USB/flash/OTP writes; TRNG registers alone are configured. */
bw_entropy_result bw_entropy_rp2350_collect(uint8_t out[BW_ENTROPY_BYTES],
                                           bw_entropy_diag *diag);
/* Fresh diagnostic-only samples, unchanged production configuration. Caller
 * excludes all other consumers. Only aggregates escape; no software-conditioned
 * output or seed is generated. Preserves shared sticky failure/repetition state. */
bw_entropy_result bw_entropy_rp2350_measure(bw_entropy_metrics *metrics,
                                           bw_entropy_diag *diag);
#endif
