#include "guard.h"

#include <string.h>

#define MONEY_CAP_SAT UINT64_C(2100000000000000)
#define MAX_FEE_SAT UINT64_C(100000)

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t le64(const uint8_t *p) {
    uint64_t n = 0;
    for (unsigned i = 0; i < 8; ++i) n |= (uint64_t)p[i] << (8u * i);
    return n;
}

static void clear_request(bwt_guard *guard) {
    memset(guard->request, 0, sizeof guard->request);
    guard->review_started_ms = 0;
}

static bwt_guard_result alarm(bwt_guard *guard, bwt_guard_fault fault) {
    clear_request(guard);
    guard->fault = fault;
    guard->state = BWT_ALARM;
    return BWT_REJECTED;
}

static void check_timeout(bwt_guard *guard, uint32_t now_ms) {
    if (guard->state == BWT_REVIEW || guard->state == BWT_APPROVED) {
        /* Unsigned subtraction handles one 32-bit tick wrap. Caller supplies
           a trusted monotonic millisecond tick, sampled at least every 30 s. */
        if ((uint32_t)(now_ms - guard->review_started_ms) > BWT_REVIEW_MAX_MS)
            (void)alarm(guard, BWT_FAULT_TIMEOUT);
    }
}

static bool recipient_valid(const uint8_t *p) {
    bool seen_nul = false;
    bool nonempty = false;
    for (unsigned i = 0; i < 32; ++i) {
        uint8_t c = p[i];
        if (c == 0) { seen_nul = true; continue; }
        if (seen_nul || !((c >= 'A' && c <= 'Z') ||
                          (c >= '0' && c <= '9') ||
                          c == '.' || c == '_' || c == '-')) return false;
        nonempty = true;
    }
    return nonempty && seen_nul;
}

void bwt_guard_init(bwt_guard *guard) {
    if (!guard) return;
    memset(guard, 0, sizeof *guard);
    guard->state = BWT_LOCKED;
}

bwt_guard_result bwt_guard_local_unlock(bwt_guard *guard) {
    if (!guard) return BWT_REJECTED;
    if (guard->state == BWT_ALARM) return BWT_REJECTED;
    if (guard->state != BWT_LOCKED) return alarm(guard, BWT_FAULT_SEQUENCE);
    guard->state = BWT_READY;
    return BWT_OK;
}

bwt_guard_result bwt_guard_prepare(bwt_guard *guard, const uint8_t *wire,
                                   size_t len, uint32_t now_ms) {
    if (!guard) return BWT_REJECTED;
    check_timeout(guard, now_ms);
    if (guard->state == BWT_ALARM) return BWT_REJECTED;
    if (guard->state == BWT_LOCKED) return alarm(guard, BWT_FAULT_SEQUENCE);
    /* A new request cancels any review or approval before validation. */
    clear_request(guard);
    guard->state = BWT_LOCKED;
    guard->fault = BWT_FAULT_NONE;
    if (!wire || len != BWT_WIRE_LEN) return alarm(guard, BWT_FAULT_FORMAT);
    uint8_t candidate[BWT_WIRE_LEN];
    memcpy(candidate, wire, sizeof candidate);
    if (candidate[0] != 'B' || candidate[1] != 'W' ||
        candidate[2] != 'T' || candidate[3] != '1' ||
        candidate[4] != 1 || candidate[6] != 0 || candidate[7] != 0 ||
        !recipient_valid(candidate + 36)) return alarm(guard, BWT_FAULT_FORMAT);
    for (unsigned i = 68; i < BWT_WIRE_LEN; ++i)
        if (candidate[i] != 0) return alarm(guard, BWT_FAULT_FORMAT);
    if (candidate[5] != 1) return alarm(guard, BWT_FAULT_NETWORK);
    uint32_t id = le32(candidate + 8);
    if (id == 0 || id <= guard->last_request_id)
        return alarm(guard, BWT_FAULT_REPLAY);
    uint64_t amount = le64(candidate + 12);
    uint64_t total = le64(candidate + 20);
    uint64_t fee = le64(candidate + 28);
    if (!amount || amount > MONEY_CAP_SAT || !total || total > MONEY_CAP_SAT ||
        !fee || amount > UINT64_MAX - fee || total != amount + fee)
        return alarm(guard, BWT_FAULT_AMOUNT);
    if (fee > MAX_FEE_SAT || fee > amount / 10u)
        return alarm(guard, BWT_FAULT_FEE);
    memcpy(guard->request, candidate, BWT_WIRE_LEN);
    guard->last_request_id = id;
    guard->review_started_ms = now_ms;
    guard->state = BWT_REVIEW;
    return BWT_OK;
}

bwt_guard_result bwt_guard_local_confirm(bwt_guard *guard, uint32_t now_ms) {
    if (!guard) return BWT_REJECTED;
    check_timeout(guard, now_ms);
    if (guard->state == BWT_ALARM) return BWT_REJECTED;
    if (guard->state != BWT_REVIEW) return alarm(guard, BWT_FAULT_SEQUENCE);
    guard->state = BWT_APPROVED;
    return BWT_OK;
}

bwt_guard_result bwt_guard_host_confirm(bwt_guard *guard, uint32_t now_ms) {
    if (!guard) return BWT_REJECTED;
    check_timeout(guard, now_ms);
    if (guard->state == BWT_ALARM) return BWT_REJECTED;
    return alarm(guard, BWT_FAULT_HOST_APPROVAL);
}

bwt_guard_result bwt_guard_release(bwt_guard *guard, const uint8_t *wire,
                                   size_t len, uint32_t now_ms) {
    if (!guard) return BWT_REJECTED;
    check_timeout(guard, now_ms);
    if (guard->state == BWT_ALARM) return BWT_REJECTED;
    if (guard->state != BWT_APPROVED) return alarm(guard, BWT_FAULT_SEQUENCE);
    if (!wire || len != BWT_WIRE_LEN) return alarm(guard, BWT_FAULT_MUTATION);
    uint8_t diff = 0;
    for (size_t i = 0; i < BWT_WIRE_LEN; ++i)
        diff |= (uint8_t)(guard->request[i] ^ wire[i]);
    if (diff) return alarm(guard, BWT_FAULT_MUTATION);
    clear_request(guard);
    guard->state = BWT_LOCKED;
    guard->fault = BWT_FAULT_NONE;
    return BWT_SIGNING_DISABLED;
}

void bwt_guard_local_clear(bwt_guard *guard) {
    if (!guard) return;
    clear_request(guard);
    guard->state = BWT_LOCKED;
    guard->fault = BWT_FAULT_NONE;
}

bwt_guard_state bwt_guard_status(bwt_guard *guard, uint32_t now_ms) {
    if (!guard) return BWT_ALARM;
    check_timeout(guard, now_ms);
    return guard->state;
}

bwt_guard_fault bwt_guard_fault_code(const bwt_guard *guard) {
    return guard ? guard->fault : BWT_FAULT_SEQUENCE;
}

bool bwt_guard_get_review(bwt_guard *guard, bwt_review *out, uint32_t now_ms) {
    if (!guard || !out) return false;
    check_timeout(guard, now_ms);
    if (guard->state != BWT_REVIEW && guard->state != BWT_APPROVED) return false;
    const uint8_t *wire = guard->request;
    out->request_id = le32(wire + 8);
    out->amount_sat = le64(wire + 12);
    out->input_total_sat = le64(wire + 20);
    out->fee_sat = le64(wire + 28);
    for (unsigned i = 0; i < 32; ++i) out->recipient[i] = (char)wire[36 + i];
    out->recipient[32] = '\0';
    return true;
}
