/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#ifndef BW_WALLET_PROTOCOL_H
#define BW_WALLET_PROTOCOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BW_PROTOCOL_HEADER_SIZE 20u
#define BW_PROTOCOL_MAX_PAYLOAD 1024u
#define BW_PROTOCOL_MAX_RESPONSE (BW_PROTOCOL_HEADER_SIZE + BW_PROTOCOL_MAX_PAYLOAD)
#define BW_PROTOCOL_APPROVAL_MS UINT32_C(60000)
#define BW_PROTOCOL_SESSION_MS UINT32_C(60000)

enum bw_protocol_op { BW_PROTOCOL_GET_INFO=1, BW_PROTOCOL_GET_STATUS=2,
    BW_PROTOCOL_GET_ACCOUNT=3, BW_PROTOCOL_CANCEL=4 };
enum bw_protocol_status { BW_PROTOCOL_OK=0, BW_PROTOCOL_NOT_AUTHORIZED=1,
    BW_PROTOCOL_BAD_REQUEST=2, BW_PROTOCOL_BAD_SESSION=3,
    BW_PROTOCOL_REPLAY=4, BW_PROTOCOL_UNSUPPORTED=5 };
enum bw_protocol_state { BW_PROTOCOL_UNARMED=0, BW_PROTOCOL_ARMED=1,
    BW_PROTOCOL_CONSUMED=2, BW_PROTOCOL_EXPIRED=3 };

/* Secure-owned, public data only. Never put this struct in an NS mailbox.
 * Session IDs correlate requests; they do not authenticate the host.
 * All calls are serialized by the Secure core0/UI dispatcher. */
typedef struct {
    uint32_t session_id, last_request_id, started_ms, approved_ms;
    size_t account_length;
    uint8_t account[BW_PROTOCOL_MAX_PAYLOAD];
    enum bw_protocol_state state;
    bool open, established;
} bw_protocol;

/* Secure adapter supplies a fresh nonzero, non-UINT32_MAX boot-local session
 * counter; never reuse it on a transport epoch change. Exhaustion fails closed.
 * The adapter owns counter lifetime. start() wipes any previous approval. */
bool bw_protocol_start(bw_protocol *p, uint32_t session_id, uint32_t now_ms);
/* Fixed BWT-PUB-2 envelope/ASCII validation only. Semantic provenance MUST be
 * bw_session_take_export after physical local confirmation, never host data.
 * Requires the caller's current Secure gates, not a value supplied by NS.
 * Rejected approval attempts revoke any existing approval. */
bool bw_protocol_local_approve(bw_protocol *p, const uint8_t *packet,
    size_t length, uint32_t now_ms, bool gates_ok);
/* gates_ok = unlocked ready wallet + export page + storage/boundary gates.
 * False closes/wipes. Both connection and approval deadlines are absolute;
 * polling/INFO/STATUS do not extend them. Unsigned millisecond wrap supported. */
void bw_protocol_tick(bw_protocol *p, uint32_t now_ms, bool gates_ok);
/* Exactly ONE 20-byte empty-payload request, no streaming or pipelining here.
 * Secure-owned, valid, disjoint buffers are required (also disjoint from p).
 * Output is cleared first. Returns response bytes or 0 when closed/invalid.
 * Malformed framing/version/length closes and wipes, with no response.
 * Insufficient output capacity also closes/wipes, never truncates an account.
 * Initial request must be GET_INFO with session=0; afterward all commands
 * require the active session and strictly increasing nonzero/non-MAX IDs.
 * GET_ACCOUNT consumes before copying to output; no replay cache exists. */
size_t bw_protocol_handle(bw_protocol *p, const uint8_t *request, size_t length,
    uint8_t *response, size_t capacity, uint32_t now_ms, bool gates_ok);
/* Revoke preserves connection/ID sequence; close also invalidates connection.
 * Neither can recall public bytes already released to NS/the host. */
void bw_protocol_revoke(bw_protocol *p);
void bw_protocol_close(bw_protocol *p);

#endif
