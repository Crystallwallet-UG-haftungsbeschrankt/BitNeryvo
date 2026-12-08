#include "wallet_core.h"
#include <string.h>
#include <limits.h>
#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)

static bw_wallet_boot good_boot(void) {
    bw_wallet_boot b = {true, true, true, true, true, true, true, false, false, false};
    return b;
}
static bool all_zero(const uint8_t *p, size_t n) {
    for (size_t i = 0u; i < n; ++i) if (p[i]) return false;
    return true;
}
static int setup(bw_wallet_core *c, uint32_t now) {
    bw_wallet_boot b = good_boot();
    bw_wallet_init(c, &b, now);
    CHECK(bw_wallet_local_pin_begin(c, "246810", 6u, now) == BW_WALLET_OK);
    CHECK(bw_wallet_local_pin_confirm(c, "246810", 6u, now) == BW_WALLET_OK);
    CHECK(c->state == BW_WALLET_READY);
    return 0;
}
static int gates(void) {
    bw_wallet_core c;
    bw_wallet_boot b = good_boot();
    CHECK(bw_wallet_tick(NULL, 0u) == BW_WALLET_BLOCKED);
    bw_wallet_init(&c, NULL, 0u);
    CHECK(c.state == BW_WALLET_BLOCKED);
    for (unsigned i = 0u; i < 7u; ++i) {
        b = good_boot();
        switch (i) {
        case 0: b.revision_accepted=false; break;
        case 1: b.ram_only=false; break;
        case 2: b.usb_disabled=false; break;
        case 3: b.boundary_readback_ok=false; break;
        case 4: b.benign_probe_ok=false; break;
        case 5: b.selftests_ok=false; break;
        default: b.boot_status_known=false; break;
        }
        bw_wallet_init(&c, &b, 0u);
        CHECK(c.state == BW_WALLET_BLOCKED);
        CHECK(bw_wallet_local_pin_begin(&c,"246810",6u,0u)==BW_WALLET_DENIED);
    }
    b = good_boot(); b.secure_boot_enabled=true; b.debug_disabled=true;
    bw_wallet_init(&c,&b,0u);
    CHECK(bw_wallet_generate_real_seed(&c)==BW_WALLET_DENIED);
    CHECK(!bw_wallet_can_sign(&c) && !bw_wallet_can_export_private(&c));
    b = good_boot(); b.dev_flash=true;
    bw_wallet_init(&c,&b,0u);
    CHECK(c.state==BW_WALLET_BLOCKED); /* contradictory storage claims */
    b.ram_only=false;
    bw_wallet_init(&c,&b,0u);
#if defined(BWT_DEV_FLASH) && BWT_DEV_FLASH == 1
    CHECK(c.state==BW_WALLET_PIN_NEW);
    CHECK(bw_wallet_generate_real_seed(&c)==BW_WALLET_DENIED);
    CHECK(!bw_wallet_can_sign(&c) && !bw_wallet_can_export_private(&c));
    b.boundary_readback_ok=false;
    bw_wallet_init(&c,&b,0u);
    CHECK(c.state==BW_WALLET_BLOCKED);
#else
    CHECK(c.state==BW_WALLET_BLOCKED); /* RAM target cannot opt in at runtime */
#endif
    return 0;
}
static int pin_and_time(void) {
    bw_wallet_core c; bw_wallet_boot b=good_boot();
    bw_wallet_init(&c,&b,0u);
    CHECK(bw_wallet_local_pin_begin(&c,NULL,6u,0u)==BW_WALLET_BAD_INPUT);
    CHECK(bw_wallet_local_pin_begin(&c,"12345",5u,0u)==BW_WALLET_BAD_INPUT);
    CHECK(bw_wallet_local_pin_begin(&c,"12345A",6u,0u)==BW_WALLET_BAD_INPUT);
    CHECK(bw_wallet_local_pin_begin(&c,"1",SIZE_MAX,0u)==BW_WALLET_BAD_INPUT);
    CHECK(bw_wallet_local_pin_confirm(&c,"246810",6u,0u)==BW_WALLET_DENIED);
    CHECK(bw_wallet_local_pin_begin(&c,"246810",6u,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_local_pin_confirm(&c,"246811",6u,1u)==BW_WALLET_MISMATCH);
    CHECK(!c.pin_set && c.state==BW_WALLET_PIN_NEW);
    CHECK(all_zero(c.pending_pin,sizeof c.pending_pin));
    CHECK(bw_wallet_local_pin_begin(&c,"246810",6u,1u)==BW_WALLET_OK);
    CHECK(bw_wallet_tick(&c,30001u)==BW_WALLET_PIN_NEW);
    CHECK(all_zero(c.pending_pin,sizeof c.pending_pin));
    CHECK(setup(&c,0u)==0);
    CHECK(all_zero(c.pending_pin,sizeof c.pending_pin));
    CHECK(bw_wallet_tick(&c,BW_WALLET_SESSION_MS-1u)==BW_WALLET_READY);
    CHECK(bw_wallet_tick(&c,BW_WALLET_SESSION_MS)==BW_WALLET_LOCKED);
    CHECK(bw_wallet_local_fixture_begin(&c,BW_WALLET_SESSION_MS)==BW_WALLET_DENIED);
    CHECK(bw_wallet_fixture_word(&c,0u,BW_WALLET_SESSION_MS+1u)==NULL);
    CHECK(setup(&c,UINT32_MAX-1000u)==0);
    CHECK(bw_wallet_tick(&c,500u)==BW_WALLET_READY); /* normal counter wrap */
    CHECK(bw_wallet_tick(&c,499u)==BW_WALLET_BLOCKED); /* backwards clock */
    CHECK(all_zero(c.pin,sizeof c.pin));
    return 0;
}
static int throttle(void) {
    bw_wallet_core c; CHECK(setup(&c,0u)==0); bw_wallet_lock(&c);
    CHECK(bw_wallet_local_unlock(&c,"bad",3u,1u)==BW_WALLET_MISMATCH);
    CHECK(bw_wallet_local_unlock(&c,NULL,0u,2u)==BW_WALLET_MISMATCH);
    CHECK(bw_wallet_local_unlock(&c,"000000",6u,3u)==BW_WALLET_MISMATCH);
    CHECK(c.failures==3u && !bw_wallet_wait_ms(&c,3u));
    CHECK(bw_wallet_local_unlock(&c,"246810",6u,4u)==BW_WALLET_OK);
    CHECK(!c.failures);bw_wallet_lock(&c);
    for(uint32_t i=0;i<3;i++)CHECK(bw_wallet_local_unlock(&c,"000000",6u,5u+i)==BW_WALLET_MISMATCH);
    CHECK(bw_wallet_local_unlock(&c,"000000",6u,8u)==BW_WALLET_WAIT);
    CHECK(c.failures==4u && bw_wallet_wait_ms(&c,8u)==1800000u);
    bw_wallet_lock(&c);bw_wallet_local_cancel(&c);
    CHECK(c.state==BW_WALLET_THROTTLED && c.failures==4u);
    CHECK(bw_wallet_local_unlock(&c,"246810",6u,1800007u)==BW_WALLET_WAIT);
    CHECK(bw_wallet_local_unlock(&c,"000000",6u,1800008u)==BW_WALLET_MISMATCH);
    CHECK(c.failures==1u && !bw_wallet_wait_ms(&c,1800008u));
    CHECK(bw_wallet_local_unlock(&c,"246810",6u,1800009u)==BW_WALLET_OK);
    bw_wallet_lock(&c);c.failures=UINT32_MAX;
    CHECK(bw_wallet_local_unlock(&c,"000000",6u,1800010u)==BW_WALLET_WAIT);
    CHECK(c.failures==UINT32_MAX && c.throttle_ms==1800000u);
    bw_wallet_boot b=good_boot();bw_wallet_init(&c,&b,0u);
    CHECK(!c.pin_set && !c.failures && c.state==BW_WALLET_PIN_NEW);
    return 0; /* Legacy volatile-only limitation is explicit. */
}
static int backup_recovery(void) {
    bw_wallet_core c; CHECK(setup(&c,0u)==0);
    CHECK(bw_wallet_local_backup_begin(&c,0u)==BW_WALLET_DENIED);
    CHECK(bw_wallet_local_fixture_begin(&c,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_local_backup_begin(&c,0u)==BW_WALLET_DENIED);
    for (unsigned i=0u;i<24u;++i) {
        const char *word=bw_wallet_fixture_word(&c,i,0u);
        CHECK(word && strcmp(word,i==23u?"art":"abandon")==0);
    }
    CHECK(bw_wallet_fixture_word(&c,24u,0u)==NULL);
    CHECK(bw_wallet_local_backup_begin(&c,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_fixture_word(&c,0u,0u)==NULL);
    CHECK(bw_wallet_challenge_index(&c)==0u);
    CHECK(bw_wallet_local_backup_answer(&c,BW_WALLET_WORD_ART,0u)==BW_WALLET_MISMATCH);
    CHECK(!c.fixture_ready && !c.backup_verified);
    CHECK(bw_wallet_local_backup_answer(&c,BW_WALLET_WORD_ABANDON,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_challenge_index(&c)==7u);
    CHECK(bw_wallet_local_backup_answer(&c,BW_WALLET_WORD_ABANDON,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_challenge_index(&c)==23u);
    CHECK(bw_wallet_local_backup_answer(&c,BW_WALLET_WORD_ART,0u)==BW_WALLET_OK);
    CHECK(c.state==BW_WALLET_READY && c.fixture_ready && c.backup_verified);
    bw_wallet_lock(&c);
    CHECK(c.fixture_ready && c.backup_verified);
    CHECK(bw_wallet_local_recovery_begin(&c,0u)==BW_WALLET_DENIED);
    CHECK(bw_wallet_local_unlock(&c,"246810",6u,0u)==BW_WALLET_OK);
    CHECK(bw_wallet_local_recovery_begin(&c,0u)==BW_WALLET_OK);
    CHECK(!c.fixture_ready && !c.backup_verified);
    CHECK(bw_wallet_local_recovery_answer(&c,BW_WALLET_WORD_ART,0u)==BW_WALLET_MISMATCH);
    CHECK(c.recovery_step==0u);
    for (unsigned i=0u;i<23u;++i)
        CHECK(bw_wallet_local_recovery_answer(&c,BW_WALLET_WORD_ABANDON,0u)==BW_WALLET_OK);
    CHECK(!c.fixture_ready);
    CHECK(bw_wallet_local_recovery_answer(&c,BW_WALLET_WORD_ART,0u)==BW_WALLET_OK);
    CHECK(c.fixture_ready && c.backup_verified && c.state==BW_WALLET_READY);
    CHECK(bw_wallet_local_fixture_begin(&c,1u)==BW_WALLET_OK);
    CHECK(bw_wallet_fixture_word(&c,0u,BW_WALLET_SESSION_MS+1u)==NULL);
    CHECK(!c.fixture_ready && !c.backup_verified);
    bw_wallet_boundary_failure(&c); bw_wallet_local_cancel(&c); bw_wallet_lock(&c);
    CHECK(c.state==BW_WALLET_BLOCKED && !c.pin_set);
    CHECK(all_zero(c.pin,sizeof c.pin));
    CHECK(!bw_wallet_can_sign(&c) && !bw_wallet_can_export_private(&c));
    return 0;
}
int bw_wallet_run_tests(void) {
    int r=gates(); if (r) return r;
    r=pin_and_time(); if (r) return r;
    r=throttle(); if (r) return r;
    return backup_recovery();
}
#ifdef BW_WALLET_TEST_MAIN
#include <stdio.h>
int main(void) {
    int r=bw_wallet_run_tests();
    printf("wallet_core: %s (failure line=%d)\n",r?"FAIL":"PASS",r);
    return r?1:0;
}
#endif

/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
