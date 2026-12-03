#ifndef BWT_WALLET_SIGNING_H
#define BWT_WALLET_SIGNING_H
#include "wallet_hd.h"
#include "wallet_psbt_review.h"

#define BWT_SIGNING_REVIEW_MS UINT32_C(300000)
/* Absolute bound for one approved on-demand unlock plus signing attempt.
 * It never extends the original review deadline. No secret is stored here. */
#define BWT_SIGNING_SECRET_OPERATION_MS UINT32_C(90000)
/* key-length + partial_sig type/pubkey + value-length + DER/SIGHASH_ALL. */
#define BWT_SIGNING_MAX_RESULT (BWT_PSBT_MAX_BYTES + BWT_PSBT_MAX_INPUTS * 108u)
typedef struct {
    uint32_t session_id,generation,now_ms;
    bool gates_ok;
} bwt_signing_context;
typedef struct {
    uint32_t session_id,generation,sequence;
    uint8_t review_id[32];
} bwt_signing_ticket;

/* MAINNET BIP84 account 0, Secure single-owner service. All pointers must be valid Secure buffers,
 * disjoint from each other/internal state; NEVER expose these APIs to NS.
 * local_public must come from the unlocked local session, never from the host.
 * This service exclusively owns wallet_psbt_review until clear/execute.
 * Every open (including failure) invalidates the old ticket. Sequence is
 * boot-local, never reset by clear; exhaustion fails closed.
 * Public REVIEW ONLY until trusted physical UI approves the exact ticket.
 * UI must present every output, amount, fee, change, RBF and locktime first.
 * Context IDs are not authentication; only the Secure adapter supplies them.
 */
bwt_psbt_result bwt_signing_open(const uint8_t *psbt,size_t length,
    const bwt_hd_public *local_public,const bwt_signing_context *context,
    bwt_signing_ticket *ticket,bwt_psbt_review *review);
bool bwt_signing_get(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context,bwt_psbt_review *review);
bool bwt_signing_approve(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context);
/* Consume final physical approval BEFORE requesting vault decryption/KDF.
 * The SHA256 must be copied from the exact locally reviewed PSBT. Any rejection
 * invalidates the ticket. Never call from USB. One begin per review only. */
bool bwt_signing_begin_secret_operation(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context,const uint8_t approved_psbt_sha256[32]);
/* For the single Secure storage owner: check before each unlock step and again
 * after KDF, BEFORE releasing plaintext. Rechecks current platform time, USB-off
 * session policy, exact snapshot hash and ticket. Does not renew either limit.
 * Main/storage must abort and wipe private scratch on false, cancellation or
 * session change. This is a validity check, never permission to start twice. */
bool bwt_signing_secret_operation_live(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context,const uint8_t approved_psbt_sha256[32]);
/* One attempt consumes approval BEFORE accessing entropy. No retry on failure.
 * Only 32-byte local BIP39 entropy, no host digest/path/private-key input.
 * Output is a PSBT with partial_sig entries; NOT a finalized transaction.
 * No bytes released until every signature and the post-operation gate pass.
 * Caller must still recheck session before any later transport release.
 * Production requires a pending on-demand operation. Other builds also accept
 * direct legacy approval for compatibility with existing development tests;
 * either is consumed before private work. The caller owns/wipes entropy and
 * passphrase buffers immediately after return, including failure paths.
 */
bool bwt_signing_execute(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context,const uint8_t entropy[32],
    uint8_t *out,size_t capacity,size_t *length);
/* Passphrase and required flag must come from the SAME unlocked local session
 * as local_public. Invalid/missing required phrases consume the ticket, too.
 * Legacy execute is exclusively for wallets with an empty BIP39 passphrase.
 * Passphrase changes/lock must invalidate the session and existing tickets. */
bool bwt_signing_execute_passphrase(const bwt_signing_ticket *ticket,
    const bwt_signing_context *context,const uint8_t entropy[32],
    const char *passphrase,size_t passphrase_len,bool passphrase_required,
    uint8_t *out,size_t capacity,size_t *length);
/* Valid only immediately after execute; gate/IO/PSBT failures are not credentials. */
bool bwt_signing_credential_mismatch(void);
void bwt_signing_tick(const bwt_signing_context *context);
void bwt_signing_clear(void);
/* Required strong platform hook: check live Secure auth/boundary/storage and
 * SAME session/generation, return current monotonic time. No NS, logging,
 * reentrancy or state mutation. Called before and after secret computation. */
bool bwt_signing_platform_gate(uint32_t session_id,uint32_t generation,
    uint32_t *now_ms);
#endif
