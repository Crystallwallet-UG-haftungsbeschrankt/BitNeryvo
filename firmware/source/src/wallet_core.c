/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "wallet_core.h"
#include <limits.h>
#include <string.h>

/* This is deliberately not a PIN KDF/vault. Only public test data is usable.
 * Volatile byte clearing limits retained demo PINs; no side-channel claim.
 */
static void wipe(void *ptr, size_t n) {
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (n--) *p++ = 0u;
}
static bool authenticated(bw_wallet_state s) {
    return s == BW_WALLET_READY || s == BW_WALLET_SEED_SHOW ||
           s == BW_WALLET_BACKUP_CHECK || s == BW_WALLET_RECOVERY;
}
static void clear_pending(bw_wallet_core *c) {
    wipe(c->pending_pin, sizeof c->pending_pin);
    c->pending_len = 0u;
    c->pending_since_ms = 0u;
    c->challenge_step = c->recovery_step = 0u;
    c->shown_words = 0u;
}
static bool pin_valid(const char *p, size_t n) {
    if (!p || n < BW_WALLET_PIN_MIN || n > BW_WALLET_PIN_MAX) return false;
    unsigned bad = 0u;
    for (size_t i = 0u; i < n; ++i) bad |= (unsigned)(p[i] < '0' || p[i] > '9');
    return bad == 0u;
}
static bool pin_matches(const uint8_t stored[BW_WALLET_PIN_MAX], uint8_t len,
                        const char *p, size_t n) {
    uint8_t candidate[BW_WALLET_PIN_MAX] = {0};
    bool valid = pin_valid(p, n);
    if (valid) memcpy(candidate, p, n);
    unsigned diff = valid ? (unsigned)(len ^ n) : 1u;
    for (size_t i = 0u; i < sizeof candidate; ++i) diff |= stored[i] ^ candidate[i];
    wipe(candidate, sizeof candidate);
    return diff == 0u;
}
void bw_wallet_boundary_failure(bw_wallet_core *c) {
    if (!c) return;
    wipe(c->pin, sizeof c->pin);
    clear_pending(c);
    c->pin_len = 0u;
    c->pin_set = c->fixture_ready = c->backup_verified = false;
    c->public_only = false;
    c->state = BW_WALLET_BLOCKED;
}
void bw_wallet_init(bw_wallet_core *c, const bw_wallet_boot *boot, uint32_t now) {
    if (!c) return;
    wipe(c, sizeof *c);
    c->state = BW_WALLET_BLOCKED;
    c->last_now_ms = c->activity_ms = now;
    c->initialized = true;
    if (!boot) return;
    c->boot = *boot;
    bool demo_storage_ok = boot->ram_only && !boot->dev_flash;
#if defined(BWT_DEV_FLASH) && BWT_DEV_FLASH == 1
    demo_storage_ok = demo_storage_ok || (boot->dev_flash && !boot->ram_only);
#endif
    if (!boot->revision_accepted || !demo_storage_ok || !boot->usb_disabled ||
        !boot->boundary_readback_ok || !boot->benign_probe_ok ||
        !boot->selftests_ok || !boot->boot_status_known) return;
    c->state = BW_WALLET_PIN_NEW;
}
void bw_wallet_lock(bw_wallet_core *c) {
    if (!c || !c->initialized || c->state == BW_WALLET_BLOCKED) return;
    clear_pending(c);
    if (c->state == BW_WALLET_THROTTLED) return; /* Never bypass delay. */
    c->state = (c->pin_set || c->public_only) ? BW_WALLET_LOCKED : BW_WALLET_PIN_NEW;
}
bool bw_wallet_enter_public_mode(bw_wallet_core *c) {
    if(!c || !c->initialized || c->state!=BW_WALLET_READY ||
       (!c->pin_set && !c->public_only) || !c->boot.usb_disabled ||
       !c->boot.boundary_readback_ok)return false;
    wipe(c->pin,sizeof c->pin);clear_pending(c);
    c->pin_len=0u;c->pin_set=false;c->public_only=true;
    return true;
}
bw_wallet_state bw_wallet_tick(bw_wallet_core *c, uint32_t now) {
    if (!c || !c->initialized) return BW_WALLET_BLOCKED;
    if ((unsigned)c->state > (unsigned)BW_WALLET_THROTTLED ||
        (authenticated(c->state) && !c->pin_set &&
         !(c->state==BW_WALLET_READY && c->public_only))) bw_wallet_boundary_failure(c);
    /* uint32 wrap is accepted; backwards/ambiguous jumps over 2^31 ms stop. */
    if ((uint32_t)(now - c->last_now_ms) > INT32_MAX) bw_wallet_boundary_failure(c);
    c->last_now_ms = now;
    if (c->state == BW_WALLET_BLOCKED) return c->state;
    if (c->state == BW_WALLET_THROTTLED &&
        (uint32_t)(now - c->throttle_since_ms) >= c->throttle_ms) {
        c->state = BW_WALLET_LOCKED;
        c->throttle_ms = 0u;c->failures=0u;
    }
    if (c->state == BW_WALLET_PIN_CONFIRM &&
        (uint32_t)(now - c->pending_since_ms) >= BW_WALLET_PIN_CONFIRM_MS) {
        clear_pending(c);
        c->state = BW_WALLET_PIN_NEW;
    }
    if (authenticated(c->state) &&
        (uint32_t)(now - c->activity_ms) >= BW_WALLET_SESSION_MS) bw_wallet_lock(c);
    return c->state;
}
uint32_t bw_wallet_wait_ms(const bw_wallet_core *c, uint32_t now) {
    if(c && c->auth_wait)return c->auth_wait(now);
    if (!c || c->state != BW_WALLET_THROTTLED) return 0u;
    uint32_t elapsed = now - c->throttle_since_ms;
    return elapsed >= c->throttle_ms ? 0u : c->throttle_ms - elapsed;
}
bw_wallet_result bw_wallet_local_pin_begin(bw_wallet_core *c, const char *p,
                                          size_t n, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_PIN_NEW) return BW_WALLET_DENIED;
    if (!pin_valid(p, n)) return BW_WALLET_BAD_INPUT;
    clear_pending(c);
    memcpy(c->pending_pin, p, n);
    c->pending_len = (uint8_t)n;
    c->pending_since_ms = now;
    c->state = BW_WALLET_PIN_CONFIRM;
    return BW_WALLET_OK;
}
bw_wallet_result bw_wallet_local_pin_confirm(bw_wallet_core *c, const char *p,
                                            size_t n, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_PIN_CONFIRM) return BW_WALLET_DENIED;
    if (!pin_matches(c->pending_pin, c->pending_len, p, n)) {
        clear_pending(c);
        c->state = BW_WALLET_PIN_NEW;
        return BW_WALLET_MISMATCH;
    }
    memcpy(c->pin, c->pending_pin, sizeof c->pin);
    c->pin_len = c->pending_len;
    c->pin_set = true;
    c->public_only = false;
    clear_pending(c);
    c->failures = 0u;
    c->activity_ms = now;
    c->state = BW_WALLET_READY;
    return BW_WALLET_OK;
}
bw_wallet_result bw_wallet_local_unlock(bw_wallet_core *c, const char *p,
                                       size_t n, uint32_t now) {
    bw_wallet_state s = bw_wallet_tick(c, now);
    if (s == BW_WALLET_THROTTLED) return BW_WALLET_WAIT;
    if (s != BW_WALLET_LOCKED || !c->pin_set) return BW_WALLET_DENIED;
    if(c->auth_begin && !c->auth_begin(now)) {
        if(c->auth_wait && c->auth_wait(now))return BW_WALLET_WAIT;
        bw_wallet_boundary_failure(c);return BW_WALLET_GATE_FAILED;
    }
    /* Malformed attempts count, too. No bypass via cancel or screen changes. */
    if (!pin_matches(c->pin, c->pin_len, p, n)) {
        if(c->auth_wrong) {
            if(!c->auth_wrong(now)){bw_wallet_boundary_failure(c);return BW_WALLET_GATE_FAILED;}
            uint32_t wait=c->auth_wait?c->auth_wait(now):0;
            if(wait){c->throttle_ms=wait;c->throttle_since_ms=now;c->state=BW_WALLET_THROTTLED;return BW_WALLET_WAIT;}
            return BW_WALLET_MISMATCH;
        }
        if (c->failures != UINT32_MAX) ++c->failures;
        if (c->failures >= 4u) {
            c->throttle_ms = 1800000u;
            c->throttle_since_ms = now;
            c->state = BW_WALLET_THROTTLED;
            return BW_WALLET_WAIT;
        }
        return BW_WALLET_MISMATCH;
    }
    c->failures = 0u;
    c->throttle_ms = 0u;
    c->activity_ms = now;
    c->state = BW_WALLET_READY;
    return BW_WALLET_OK;
}
bw_wallet_result bw_wallet_local_fixture_begin(bw_wallet_core *c, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_READY || c->public_only) return BW_WALLET_DENIED;
    clear_pending(c);
    c->fixture_ready = c->backup_verified = false;
    c->activity_ms = now;
    c->state = BW_WALLET_SEED_SHOW;
    return BW_WALLET_OK;
}
const char *bw_wallet_fixture_word(bw_wallet_core *c, unsigned i, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_SEED_SHOW || i >= BW_WALLET_WORD_COUNT)
        return NULL;
    c->shown_words |= UINT32_C(1) << i;
    /* Rendering does not extend session: an unattended page must lock. */
    return i == 23u ? "art" : "abandon";
}
bw_wallet_result bw_wallet_local_backup_begin(bw_wallet_core *c, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_SEED_SHOW ||
        c->shown_words != UINT32_C(0xffffff)) return BW_WALLET_DENIED;
    c->challenge_step = 0u;
    c->activity_ms = now;
    c->state = BW_WALLET_BACKUP_CHECK;
    return BW_WALLET_OK;
}
uint32_t bw_wallet_challenge_index(const bw_wallet_core *c) {
    static const uint8_t indices[BW_WALLET_CHALLENGE_COUNT] = {0u, 7u, 23u};
    if (!c || c->state != BW_WALLET_BACKUP_CHECK ||
        c->challenge_step >= BW_WALLET_CHALLENGE_COUNT) return UINT32_MAX;
    return indices[c->challenge_step];
}
static bw_wallet_word expected_word(unsigned i) {
    return i == 23u ? BW_WALLET_WORD_ART : BW_WALLET_WORD_ABANDON;
}
bw_wallet_result bw_wallet_local_backup_answer(bw_wallet_core *c, bw_wallet_word word,
                                              uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_BACKUP_CHECK) return BW_WALLET_DENIED;
    uint32_t i = bw_wallet_challenge_index(c);
    if (i == UINT32_MAX) { bw_wallet_boundary_failure(c); return BW_WALLET_GATE_FAILED; }
    c->activity_ms = now;
    if (word != expected_word(i)) { c->challenge_step = 0u; return BW_WALLET_MISMATCH; }
    if (++c->challenge_step == BW_WALLET_CHALLENGE_COUNT) {
        clear_pending(c);
        c->fixture_ready = c->backup_verified = true;
        c->state = BW_WALLET_READY;
    }
    return BW_WALLET_OK;
}
bw_wallet_result bw_wallet_local_recovery_begin(bw_wallet_core *c, uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_READY || c->public_only) return BW_WALLET_DENIED;
    clear_pending(c);
    c->fixture_ready = c->backup_verified = false;
    c->activity_ms = now;
    c->state = BW_WALLET_RECOVERY;
    return BW_WALLET_OK;
}
bw_wallet_result bw_wallet_local_recovery_answer(bw_wallet_core *c, bw_wallet_word word,
                                                uint32_t now) {
    if (bw_wallet_tick(c, now) != BW_WALLET_RECOVERY) return BW_WALLET_DENIED;
    if (c->recovery_step >= BW_WALLET_WORD_COUNT) {
        bw_wallet_boundary_failure(c); return BW_WALLET_GATE_FAILED;
    }
    c->activity_ms = now;
    if (word != expected_word(c->recovery_step)) {
        c->recovery_step = 0u;
        return BW_WALLET_MISMATCH;
    }
    if (++c->recovery_step == BW_WALLET_WORD_COUNT) {
        clear_pending(c);
        c->fixture_ready = c->backup_verified = true;
        c->state = BW_WALLET_READY;
    }
    return BW_WALLET_OK;
}
void bw_wallet_local_cancel(bw_wallet_core *c) {
    if (!c || !c->initialized || c->state == BW_WALLET_BLOCKED) return;
    bool was_authenticated = authenticated(c->state);
    clear_pending(c);
    if (was_authenticated) c->state = BW_WALLET_READY;
    else if (c->state == BW_WALLET_PIN_CONFIRM) c->state = BW_WALLET_PIN_NEW;
}
bw_wallet_result bw_wallet_generate_real_seed(bw_wallet_core *c) {
    (void)c;
    return BW_WALLET_DENIED;
}
bool bw_wallet_can_sign(const bw_wallet_core *c) { (void)c; return false; }
bool bw_wallet_can_export_private(const bw_wallet_core *c) { (void)c; return false; }
