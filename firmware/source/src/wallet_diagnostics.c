/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS. */
#include "wallet_diagnostics.h"
#include "wallet_bip39.h"
#include "wallet_entropy.h"
#include "wallet_entropy_rp2350.h"
#include "sha2.h"
#include "hmac.h"
#include "pbkdf2.h"
#include "hmac_drbg.h"
#include <string.h>

/* Public known-answer values in their native byte representation. */
static const uint8_t expected_sha256_abc[] = {
    0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea, 0x41, 0x41, 0x40, 0xde,
    0x5d, 0xae, 0x22, 0x23, 0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c,
    0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad
};
static const uint8_t expected_sha512_abc[] = {
    0xdd, 0xaf, 0x35, 0xa1, 0x93, 0x61, 0x7a, 0xba, 0xcc, 0x41, 0x73, 0x49,
    0xae, 0x20, 0x41, 0x31, 0x12, 0xe6, 0xfa, 0x4e, 0x89, 0xa9, 0x7e, 0xa2,
    0x0a, 0x9e, 0xee, 0xe6, 0x4b, 0x55, 0xd3, 0x9a, 0x21, 0x92, 0x99, 0x2a,
    0x27, 0x4f, 0xc1, 0xa8, 0x36, 0xba, 0x3c, 0x23, 0xa3, 0xfe, 0xeb, 0xbd,
    0x45, 0x4d, 0x44, 0x23, 0x64, 0x3c, 0xe8, 0x0e, 0x2a, 0x9a, 0xc9, 0x4f,
    0xa5, 0x4c, 0xa4, 0x9f
};
static const uint8_t expected_hmac256[] = {
    0xb0, 0x34, 0x4c, 0x61, 0xd8, 0xdb, 0x38, 0x53, 0x5c, 0xa8, 0xaf, 0xce,
    0xaf, 0x0b, 0xf1, 0x2b, 0x88, 0x1d, 0xc2, 0x00, 0xc9, 0x83, 0x3d, 0xa7,
    0x26, 0xe9, 0x37, 0x6c, 0x2e, 0x32, 0xcf, 0xf7
};
static const uint8_t expected_hmac512[] = {
    0x87, 0xaa, 0x7c, 0xde, 0xa5, 0xef, 0x61, 0x9d, 0x4f, 0xf0, 0xb4, 0x24,
    0x1a, 0x1d, 0x6c, 0xb0, 0x23, 0x79, 0xf4, 0xe2, 0xce, 0x4e, 0xc2, 0x78,
    0x7a, 0xd0, 0xb3, 0x05, 0x45, 0xe1, 0x7c, 0xde, 0xda, 0xa8, 0x33, 0xb7,
    0xd6, 0xb8, 0xa7, 0x02, 0x03, 0x8b, 0x27, 0x4e, 0xae, 0xa3, 0xf4, 0xe4,
    0xbe, 0x9d, 0x91, 0x4e, 0xeb, 0x61, 0xf1, 0x70, 0x2e, 0x69, 0x6c, 0x20,
    0x3a, 0x12, 0x68, 0x54
};
static const uint8_t expected_kdf256[] = {
    0xae, 0x4d, 0x0c, 0x95, 0xaf, 0x6b, 0x46, 0xd3, 0x2d, 0x0a, 0xdf, 0xf9,
    0x28, 0xf0, 0x6d, 0xd0, 0x2a, 0x30, 0x3f, 0x8e, 0xf3, 0xc2, 0x51, 0xdf,
    0xd6, 0xe2, 0xd8, 0x5a, 0x95, 0x47, 0x4c, 0x43, 0x83
};
static const uint8_t expected_kdf512[] = {
    0xe1, 0xd9, 0xc1, 0x6a, 0xa6, 0x81, 0x70, 0x8a, 0x45, 0xf5, 0xc7, 0xc4,
    0xe2, 0x15, 0xce, 0xb6, 0x6e, 0x01, 0x1a, 0x2e, 0x9f, 0x00, 0x40, 0x71,
    0x3f, 0x18, 0xae, 0xfd, 0xb8, 0x66, 0xd5, 0x3c, 0xf7, 0x6c, 0xab, 0x28,
    0x68, 0xa3, 0x9b, 0x9f, 0x78, 0x40, 0xed, 0xce, 0x4f, 0xef, 0x5a, 0x82,
    0xbe, 0x67, 0x33, 0x5c, 0x77, 0xa6, 0x06, 0x8e, 0x04, 0x11, 0x27, 0x54,
    0xf2, 0x7c, 0xcf, 0x4e, 0x47
};
static const uint8_t expected_drbg[] = {
    0x76, 0xfc, 0x79, 0xfe, 0x9b, 0x50, 0xbe, 0xcc, 0xc9, 0x91, 0xa1, 0x1b,
    0x56, 0x35, 0x78, 0x3a, 0x83, 0x53, 0x6a, 0xdd, 0x03, 0xc1, 0x57, 0xfb,
    0x30, 0x64, 0x5e, 0x61, 0x1c, 0x28, 0x98, 0xbb,
    0x2b, 0x1b, 0xc2, 0x15, 0x00, 0x02, 0x09, 0x20, 0x8c, 0xd5, 0x06, 0xcb,
    0x28, 0xda, 0x2a, 0x51, 0xbd, 0xb0, 0x38, 0x26, 0xaa, 0xf2, 0xbd, 0x23,
    0x35, 0xd5, 0x76, 0xd5, 0x19, 0x16, 0x08, 0x42, 0xe7, 0x15, 0x8a, 0xd0,
    0x94, 0x9d, 0x1a, 0x9e, 0xc3, 0xe6, 0x6e, 0xa1, 0xb1, 0xa0, 0x64, 0xb0,
    0x05, 0xde, 0x91, 0x4e, 0xac, 0x2e, 0x9d, 0x4f, 0x2d, 0x72, 0xa8, 0x61,
    0x6a, 0x80, 0x22, 0x54, 0x22, 0x91, 0x82, 0x50, 0xff, 0x66, 0xa4, 0x1b,
    0xd2, 0xf8, 0x64, 0xa6, 0xa3, 0x8c, 0xc5, 0xb6, 0x49, 0x9d, 0xc4, 0x3f,
    0x7f, 0x2b, 0xd0, 0x9e, 0x1e, 0x0f, 0x8f, 0x58, 0x85, 0x93, 0x51, 0x24
};
static const uint8_t expected_conditioner[] = {
    0x48, 0x15, 0xa4, 0xef, 0x7c, 0x70, 0x3c, 0x72, 0x35, 0x05, 0xaa, 0x07,
    0x11, 0xfa, 0x89, 0x88, 0x91, 0x7d, 0x04, 0x10, 0xa2, 0xcc, 0x4a, 0x54,
    0xd7, 0x3f, 0xd9, 0x65, 0x2f, 0xa0, 0x36, 0xb2
};
static int zero(const uint8_t *p, size_t n) {
    uint8_t different = 0;
    for (size_t i = 0; i < n; ++i) different |= p[i];
    return different == 0;
}
static int kat_sha2(void) {
    uint8_t out[64] = {0};
    static const uint8_t abc[] = {'a','b','c'};
    sha256_Raw(abc, sizeof abc, out);
    int ok = (memcmp(out, expected_sha256_abc, sizeof expected_sha256_abc) == 0);
    sha512_Raw(abc, sizeof abc, out);
    ok &= (memcmp(out, expected_sha512_abc, sizeof expected_sha512_abc) == 0);
    bw_entropy_clear(out, sizeof out);
    return ok;
}
static int kat_hmac(void) {
    uint8_t key[20], out[64] = {0};
    static const uint8_t msg[] = "Hi There";
    memset(key, 0x0b, sizeof key);
    hmac_sha256(key, sizeof key, msg, sizeof msg-1u, out);
    int ok = (memcmp(out, expected_hmac256, sizeof expected_hmac256) == 0);
    hmac_sha512(key, sizeof key, msg, sizeof msg-1u, out);
    ok &= (memcmp(out, expected_hmac512, sizeof expected_hmac512) == 0);
    bw_entropy_clear(key, sizeof key);
    bw_entropy_clear(out, sizeof out);
    return ok;
}
static int kat_pbkdf2(void) {
    uint8_t out[65] = {0};
    static const uint8_t password[] = "password", salt[] = "salt";
    pbkdf2_hmac_sha256(password, 8, salt, 4, 2, out, 33);
    int ok = (memcmp(out, expected_kdf256, sizeof expected_kdf256) == 0);
    pbkdf2_hmac_sha512(password, 8, salt, 4, 2, out, 65);
    ok &= (memcmp(out, expected_kdf512, sizeof expected_kdf512) == 0);
    bw_entropy_clear(out, sizeof out);
    return ok;
}
static int kat_drbg(void) {
    static const uint8_t entropy[32] = {
        0x06,0x03,0x2c,0xd5,0xee,0xd3,0x3f,0x39,0x26,0x5f,0x49,0xec,0xb1,0x42,0xc5,0x11,
        0xda,0x9a,0xff,0x2a,0xf7,0x12,0x03,0xbf,0xfa,0xf3,0x4a,0x9c,0xa5,0xbd,0x9c,0x0d};
    static const uint8_t nonce[16] = {
        0x0e,0x66,0xf7,0x1e,0xdc,0x43,0xe4,0x2a,0x45,0xad,0x3c,0x6f,0xc6,0xcd,0xc4,0xdf};
    static const uint8_t reseed[32] = {
        0x01,0x92,0x0a,0x4e,0x66,0x9e,0xd3,0xa8,0x5a,0xe8,0xa3,0x3b,0x35,0xa7,0x4a,0xd7,
        0xfb,0x2a,0x6b,0xb4,0xcf,0x39,0x5c,0xe0,0x03,0x34,0xa9,0xc9,0xa5,0xa5,0xd5,0x52};
    HMAC_DRBG_CTX ctx;
    _Static_assert(sizeof expected_drbg == 128u, "Complete 1024-bit CAVP result required");
    uint8_t out[sizeof expected_drbg] = {0};
    hmac_drbg_init(&ctx, entropy, sizeof entropy, nonce, sizeof nonce);
    hmac_drbg_reseed(&ctx, reseed, sizeof reseed, NULL, 0);
    hmac_drbg_generate(&ctx, out, sizeof out);
    hmac_drbg_generate(&ctx, out, sizeof out);
    int ok = (memcmp(out, expected_drbg, sizeof expected_drbg) == 0);
    bw_entropy_clear(&ctx, sizeof ctx);
    bw_entropy_clear(out, sizeof out);
    return ok;
}
static int kat_bip39(void) {
    uint8_t source[32] = {0}, recovered[32] = {0};
    char words[BWT_BIP39_MNEMONIC_CAPACITY] = {0};
    size_t length = 0;
    int ok = bwt_bip39_from_entropy(source, 32, words, sizeof words);
    if (ok) {
        static const char first[] = "abandon ";
        size_t pos = 0;
        for (unsigned i = 0; i < 23u; ++i) {
            if (memcmp(words + pos, first, sizeof first - 1u) != 0) ok = 0;
            pos += sizeof first - 1u;
        }
        ok &= strcmp(words + pos, "art") == 0;
        ok &= bwt_bip39_recover(words, strlen(words), recovered, sizeof recovered, &length);
        ok &= length == 32 && zero(recovered, sizeof recovered);
        memcpy(words + pos, "add", 3); /* valid word, invalid checksum */
        ok &= !bwt_bip39_validate(words, strlen(words));
    }
    bw_entropy_clear(source, sizeof source);
    bw_entropy_clear(recovered, sizeof recovered);
    bw_entropy_clear(words, sizeof words);
    return ok;
}
typedef struct { unsigned calls, mode; } fixture_reader;
static bw_entropy_result read_fixture(void *ctx, uint8_t out[24], uint32_t *status) {
    fixture_reader *reader = (fixture_reader *)ctx;
    if (reader->mode == 3u && reader->calls == 3u) {
        memset(out, 0xa5, 24);
        *status = 8;
        return BW_ENTROPY_TIMEOUT;
    }
    for (unsigned j = 0; j < 24; ++j)
        out[j] = (uint8_t)((reader->mode == 2u ? 0u : reader->calls*29u) + j*7u + 1u);
    if (reader->mode == 1u) memset(out, 0, 24);
    ++reader->calls;
    *status = 1;
    return BW_ENTROPY_OK;
}
static int kat_conditioner(void) {
    fixture_reader reader = {0};
    bw_entropy_diag diag = {0};
    uint8_t out[32] = {0};
    int ok = bw_entropy_hardware_collect(read_fixture, &reader, out, &diag) == BW_ENTROPY_OK;
    ok &= reader.calls == 8 && diag.blocks == 8 && diag.hardware_status == 1;
    ok &= (memcmp(out, expected_conditioner, sizeof expected_conditioner) == 0);
    /* Public fixed conditioner KAT only. No mnemonic-to-seed/HD/session path,
     * and no live sample is ever supplied to this function. */
    /* Synthetic callbacks only; no MMIO fault injection or physical TRNG test. */
    const bw_entropy_result negative[] = {BW_ENTROPY_STUCK, BW_ENTROPY_REPEAT, BW_ENTROPY_TIMEOUT};
    for (unsigned mode = 1u; mode <= 3u; ++mode) {
        reader.calls = 0;
        reader.mode = mode;
        memset(out, 0xa5, sizeof out);
        ok &= bw_entropy_hardware_collect(read_fixture, &reader, out, &diag) == negative[mode-1u];
        ok &= zero(out, sizeof out);
    }
    bw_entropy_clear(out, sizeof out);
    bw_entropy_clear(&diag, sizeof diag);
    return ok;
}
static int kat_trng(bw_diagnostics_report *report) {
    bw_entropy_diag diag = {0};
    uint32_t before=report->metrics.blocks;
    if(!bw_entropy_metrics_valid(&report->metrics) ||
       before%BW_ENTROPY_BLOCKS!=0u ||
       before>BW_ENTROPY_MEASUREMENT_BLOCKS-BW_ENTROPY_BLOCKS) {
        report->failure_reason=BW_DIAG_REASON_REPORT;
        return 0;
    }
    bw_entropy_result result = bw_entropy_rp2350_measure(&report->metrics, &diag);
    report->hardware_status = diag.hardware_status;
    report->blocks = report->metrics.blocks;
    /* Preserve the specific acquisition failure before wiping its local report.
     * Neither these public codes nor statistics contain entropy bytes. */
    if(result!=BW_ENTROPY_OK)report->failure_reason=(uint32_t)result;
    else if(diag.result!=BW_ENTROPY_OK)report->failure_reason=(uint32_t)diag.result;
    int ok = result == BW_ENTROPY_OK && diag.result == BW_ENTROPY_OK &&
        diag.blocks == BW_ENTROPY_BLOCKS && bw_entropy_metrics_valid(&report->metrics) &&
        report->metrics.blocks==before+BW_ENTROPY_BLOCKS;
    bw_entropy_clear(&diag, sizeof diag);
    if(!ok) {
        if(!report->failure_reason)report->failure_reason=BW_DIAG_REASON_REPORT;
        return 0;
    }
    if(report->metrics.blocks<BW_ENTROPY_MEASUREMENT_BLOCKS)return 2;
    if(bw_entropy_window_plausible(&report->metrics))return 1;
    report->failure_reason=BW_DIAG_REASON_WINDOW;
    return 0;
}
void bw_diagnostics_start(bw_diagnostics_report *report) {
    if (!report || report->state == BW_DIAG_FAIL || report->state == BW_DIAG_RUNNING) return;
    report->completed_mask = report->failed_mask = report->hardware_status = report->blocks = 0;
    report->next_test = 0;
    bw_entropy_metrics_init(&report->metrics);
    report->started_ms=report->elapsed_ms=0u;
    report->failure_reason=0u;
    report->state = BW_DIAG_RUNNING;
}
void bw_diagnostics_step(bw_diagnostics_report *report) {
    if (!report || report->state != BW_DIAG_RUNNING) return;
    const uint8_t id = report->next_test;
    if (id >= BW_DIAG_COUNT || report->failed_mask != 0u || report->failure_reason != 0u ||
        report->completed_mask != (((uint32_t)1u << id) - 1u)) {
        report->failed_mask |= (uint32_t)1u << 31;
        report->failure_reason=BW_DIAG_REASON_REPORT;
        report->state = BW_DIAG_FAIL;
        return;
    }
    int ok = 0;
    switch (id) {
    case BW_DIAG_SHA2: ok = kat_sha2(); break;
    case BW_DIAG_HMAC: ok = kat_hmac(); break;
    case BW_DIAG_PBKDF2: ok = kat_pbkdf2(); break;
    case BW_DIAG_DRBG: ok = kat_drbg(); break;
    case BW_DIAG_BIP39: ok = kat_bip39(); break;
    case BW_DIAG_CONDITIONER: ok = kat_conditioner(); break;
    case BW_DIAG_TRNG: ok = kat_trng(report); break;
    default: report->state = BW_DIAG_FAIL; return;
    }
    /* An incomplete measurement can never complete the TRNG row or PASS. */
    if(id==BW_DIAG_TRNG && ok==2)return;
    report->completed_mask |= (uint32_t)1u << id;
    if (!ok) {
        if(!report->failure_reason)report->failure_reason=BW_DIAG_REASON_KAT;
        report->failed_mask |= (uint32_t)1u << id; report->state = BW_DIAG_FAIL; return;
    }
    report->next_test = (uint8_t)(id + 1u);
    if (report->next_test == BW_DIAG_COUNT) {
        if (report->completed_mask == (((uint32_t)1u << BW_DIAG_COUNT) - 1u) &&
            report->failed_mask == 0u) report->state = BW_DIAG_PASS;
        else {
            report->failure_reason=BW_DIAG_REASON_REPORT;
            report->failed_mask |= (uint32_t)1u << 31; report->state = BW_DIAG_FAIL;
        }
    }
}
void bw_diagnostics_cancel(bw_diagnostics_report *report) {
    if (report && report->state == BW_DIAG_RUNNING) report->state = BW_DIAG_CANCELLED;
}
const char *bw_diagnostics_failure_text_locale(uint32_t reason, bool english) {
    switch(reason) {
    case BW_ENTROPY_BAD_INPUT: return english ? "RNG INPUT INVALID" : "RNG EINGABE UNGUELTIG";
    case BW_ENTROPY_INCOMPLETE: return english ? "RNG INCOMPLETE" : "RNG UNVOLLSTAENDIG";
    case BW_ENTROPY_HW_HEALTH: return english ? "RNG SOURCE TEST FAILED" : "RNG QUELLENTEST FEHLER";
    case BW_ENTROPY_TIMEOUT: return english ? "RNG TIMEOUT" : "RNG ZEITLIMIT";
    case BW_ENTROPY_CONFIG: return english ? "RNG CONFIGURATION" : "RNG KONFIGURATION";
    case BW_ENTROPY_STUCK: return english ? "RNG CONSTANT DATA" : "RNG KONSTANTE DATEN";
    case BW_ENTROPY_REPEAT: return english ? "RNG REPEATED DATA" : "RNG WIEDERHOLUNG";
    case BW_ENTROPY_FAILED: return english ? "RNG LOCKED" : "RNG GESPERRT";
    case BW_ENTROPY_CONSUMED: return english ? "RNG ALREADY CONSUMED" : "RNG BEREITS VERBRAUCHT";
    case BW_DIAG_REASON_REPORT: return english ? "INVALID TEST DATA" : "TESTDATEN UNGUELTIG";
    case BW_DIAG_REASON_WINDOW: return english ? "RNG SAMPLE WINDOW FAILED" : "RNG MESSFENSTER FEHLER";
    case BW_DIAG_REASON_KAT: return english ? "CRYPTO REFERENCE FAILED" : "KRYPTO SOLLWERT FEHLER";
    default: return english ? "UNKNOWN TEST REASON" : "TESTGRUND UNBEKANNT";
    }
}

const char *bw_diagnostics_failure_text(uint32_t reason) {
    return bw_diagnostics_failure_text_locale(reason, false);
}
