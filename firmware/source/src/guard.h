#ifndef BWT_GUARD_H
#define BWT_GUARD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BWT_WIRE_LEN 128u
#define BWT_REVIEW_MAX_MS 30000u

typedef enum {
    BWT_LOCKED = 0,
    BWT_READY,
    BWT_REVIEW,
    BWT_APPROVED,
    BWT_ALARM
} bwt_guard_state;

typedef enum {
    BWT_FAULT_NONE = 0,
    BWT_FAULT_FORMAT,
    BWT_FAULT_NETWORK,
    BWT_FAULT_REPLAY,
    BWT_FAULT_AMOUNT,
    BWT_FAULT_FEE,
    BWT_FAULT_MUTATION,
    BWT_FAULT_HOST_APPROVAL,
    BWT_FAULT_TIMEOUT,
    BWT_FAULT_SEQUENCE
} bwt_guard_fault;

typedef enum {
    BWT_OK = 0,
    BWT_REJECTED,
    BWT_SIGNING_DISABLED
} bwt_guard_result;

typedef struct {
    uint32_t request_id;
    uint64_t amount_sat;
    uint64_t input_total_sat;
    uint64_t fee_sat;
    char recipient[33];
} bwt_review;

/* Internal state belongs to trusted local firmware; never expose this object
   or the local-confirm/clear functions through a host command dispatcher. */
typedef struct {
    uint8_t request[BWT_WIRE_LEN];
    uint32_t last_request_id;
    uint32_t review_started_ms;
    bwt_guard_state state;
    bwt_guard_fault fault;
} bwt_guard;

void bwt_guard_init(bwt_guard *guard);
/* Trusted physical/local unlock only, never reachable from the host API. */
bwt_guard_result bwt_guard_local_unlock(bwt_guard *guard);
bwt_guard_result bwt_guard_prepare(bwt_guard *guard, const uint8_t *wire,
                                   size_t len, uint32_t now_ms);
bwt_guard_result bwt_guard_local_confirm(bwt_guard *guard, uint32_t now_ms);
bwt_guard_result bwt_guard_host_confirm(bwt_guard *guard, uint32_t now_ms);
bwt_guard_result bwt_guard_release(bwt_guard *guard, const uint8_t *wire,
                                   size_t len, uint32_t now_ms);
/* Trusted local UI action only. Keeps last_request_id to reject replay. */
void bwt_guard_local_clear(bwt_guard *guard);
bwt_guard_state bwt_guard_status(bwt_guard *guard, uint32_t now_ms);
bwt_guard_fault bwt_guard_fault_code(const bwt_guard *guard);
bool bwt_guard_get_review(bwt_guard *guard, bwt_review *out, uint32_t now_ms);

#endif
