/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#ifndef BW_WALLET_CORE_H
#define BW_WALLET_CORE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* PUBLIC FIXTURE demo with volatile state. No production PIN vault or seed service.
 * All local_* entrypoints belong exclusively to trusted physical UI code.
 * Never expose this struct, PIN buffers or entrypoints through host APIs.
 */
#define BW_WALLET_PIN_MIN 6u
#define BW_WALLET_PIN_MAX 12u
#define BW_WALLET_WORD_COUNT 24u
#define BW_WALLET_CHALLENGE_COUNT 3u
#define BW_WALLET_SESSION_MS 120000u
#define BW_WALLET_PIN_CONFIRM_MS 30000u

typedef enum {
    BW_WALLET_BLOCKED = 0, BW_WALLET_PIN_NEW, BW_WALLET_PIN_CONFIRM,
    BW_WALLET_LOCKED, BW_WALLET_READY, BW_WALLET_SEED_SHOW,
    BW_WALLET_BACKUP_CHECK, BW_WALLET_RECOVERY, BW_WALLET_THROTTLED
} bw_wallet_state;
typedef enum {
    BW_WALLET_OK = 0, BW_WALLET_DENIED, BW_WALLET_BAD_INPUT,
    BW_WALLET_MISMATCH, BW_WALLET_WAIT, BW_WALLET_EXPIRED,
    BW_WALLET_GATE_FAILED
} bw_wallet_result;
/* These are PUBLIC FIXTURE choices, not general BIP39 wordlist indices. */
typedef enum { BW_WALLET_WORD_INVALID=0, BW_WALLET_WORD_ABANDON,
               BW_WALLET_WORD_ART } bw_wallet_word;
typedef struct {
    bool revision_accepted;
    bool ram_only;
    bool usb_disabled;
    bool boundary_readback_ok;
    bool benign_probe_ok;
    bool selftests_ok;
    bool boot_status_known;
    bool secure_boot_enabled; /* observation only; never inferred from a logo */
    bool debug_disabled;      /* observation only */
    bool dev_flash;           /* separate, explicitly compiled development mode */
} bw_wallet_boot;
typedef struct {
    bw_wallet_state state;
    bw_wallet_boot boot;
    bool pin_set, fixture_ready, backup_verified;
    bool public_only; /* Authenticated public menu; PIN erased, re-open vault after lock. */
    uint8_t pin[BW_WALLET_PIN_MAX], pending_pin[BW_WALLET_PIN_MAX];
    uint8_t pin_len, pending_len, challenge_step, recovery_step;
    uint32_t failures, last_now_ms, activity_ms, pending_since_ms;
    uint32_t throttle_since_ms, throttle_ms;
    uint32_t shown_words;
    bool initialized;
    /* Secure persistent-storage owner installs shared whole-login gates. A
     * successful PIN is only one factor; owner completes authentication later. */
    bool (*auth_begin)(uint32_t now);
    bool (*auth_wrong)(uint32_t now);
    uint32_t (*auth_wait)(uint32_t now);
} bw_wallet_core;

void bw_wallet_init(bw_wallet_core *core, const bw_wallet_boot *boot, uint32_t now_ms);
bw_wallet_state bw_wallet_tick(bw_wallet_core *core, uint32_t now_ms);
/* Any failed live boundary check is sticky until full RAM reinitialization. */
void bw_wallet_boundary_failure(bw_wallet_core *core);
bw_wallet_result bw_wallet_local_pin_begin(bw_wallet_core *core, const char *digits,
                                          size_t len, uint32_t now_ms);
bw_wallet_result bw_wallet_local_pin_confirm(bw_wallet_core *core, const char *digits,
                                            size_t len, uint32_t now_ms);
bw_wallet_result bw_wallet_local_unlock(bw_wallet_core *core, const char *digits,
                                       size_t len, uint32_t now_ms);
void bw_wallet_lock(bw_wallet_core *core);
/* Authenticated READY only. Erases PIN/pending; lock cannot use local PIN unlock. */
bool bw_wallet_enter_public_mode(bw_wallet_core *core);
uint32_t bw_wallet_wait_ms(const bw_wallet_core *core, uint32_t now_ms);
bw_wallet_result bw_wallet_local_fixture_begin(bw_wallet_core *core, uint32_t now_ms);
/* Words accessible only while the authenticated SEED_SHOW screen is active. */
const char *bw_wallet_fixture_word(bw_wallet_core *core, unsigned index, uint32_t now_ms);
bw_wallet_result bw_wallet_local_backup_begin(bw_wallet_core *core, uint32_t now_ms);
/* Zero-based requested word position; UINT32_MAX when no challenge is active. */
uint32_t bw_wallet_challenge_index(const bw_wallet_core *core);
bw_wallet_result bw_wallet_local_backup_answer(bw_wallet_core *core, bw_wallet_word word,
                                              uint32_t now_ms);
bw_wallet_result bw_wallet_local_recovery_begin(bw_wallet_core *core, uint32_t now_ms);
/* Exactly 24 public-fixture word choices. A wrong answer resets progress. */
bw_wallet_result bw_wallet_local_recovery_answer(bw_wallet_core *core, bw_wallet_word word,
                                                uint32_t now_ms);
void bw_wallet_local_cancel(bw_wallet_core *core);
/* Permanently denied in this build, even if caller claims secure boot is on. */
bw_wallet_result bw_wallet_generate_real_seed(bw_wallet_core *core);
bool bw_wallet_can_sign(const bw_wallet_core *core);
bool bw_wallet_can_export_private(const bw_wallet_core *core);
int bw_wallet_run_tests(void);
#endif
