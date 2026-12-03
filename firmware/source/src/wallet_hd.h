#ifndef BWT_WALLET_HD_H
#define BWT_WALLET_HD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BWT_HD_TPUB_CAPACITY 113u
#define BWT_HD_DESCRIPTOR_CAPACITY 192u
#define BWT_HD_ADDRESS_CAPACITY 76u
#define BWT_HD_MAX_INDEX 999999u
#define BWT_HD_PASSPHRASE_MAX 128u

typedef struct {
    char master_fingerprint[9];
    char account_tpub[BWT_HD_TPUB_CAPACITY]; /* Legacy member name; MAINNET raw xpub. */
    char receive_descriptor[BWT_HD_DESCRIPTOR_CAPACITY];
    char change_descriptor[BWT_HD_DESCRIPTOR_CAPACITY];
} bwt_hd_public;

/* MAINNET BIP84 account 0: m/84'/0'/0', BIP39 English, exactly 32 entropy bytes,
 * printable ASCII BIP39 passphrase (already NFKD), at most128 bytes.
 * Spaces and case are significant; no trimming or silent truncation.
 * These open/address APIs do not sign or serialize private
 * keys and do not accept arbitrary paths.
 * Caller authorizes session and owns/erases entropy; buffers must not overlap.
 * Single serialized Secure-context instance, NOT an NS-callable pointer API.
 * All seed/private-node scratch is erased before return; only account PUBLIC
 * node remains for address derivation. Failed open invalidates the old account.
 * No persistent storage; no RNG for seed generation is provided here. */
bool bwt_hd_open_entropy(const uint8_t *entropy, size_t entropy_len,
                         bwt_hd_public *out);
/* Explicit length: no terminator required on input. A non-NULL pointer is
 * required even for the empty passphrase. Legacy open uses the empty phrase.
 * Passphrase is borrowed only for this call and never cached by HD. */
bool bwt_hd_passphrase_valid(const char *passphrase,size_t passphrase_len);
bool bwt_hd_open_entropy_passphrase(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,bwt_hd_public *out);
bool bwt_hd_address(unsigned branch, uint32_t index, char *out, size_t capacity);
void bwt_hd_clear(void);
/* Retains only a previously derived public BIP84 account. No entropy is read.
 * Clears all private workspace, including signing workspace, and rejects a
 * missing/malformed/private account. Repeated public address derivation works. */
bool bwt_hd_enter_public_mode(void);

#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#include "wallet_psbt_review.h"
typedef struct {
    uint8_t count,length[BWT_PSBT_MAX_INPUTS];
    uint8_t der[BWT_PSBT_MAX_INPUTS][72]; /* DER only; no sighash byte. */
} bwt_hd_signatures;
/* INTERNAL Secure signing-service primitive, not a user authorization API.
 * Reads only the review_id-bound trusted parser snapshot; accepts no digest or
 * path from a caller. Caller must already have consumed local approval.
 * Derived keys must match every reviewed compressed pubkey. All private
 * workspace erased before return. Synchronous, nonreentrant, no USB callbacks.
 */
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
bool bwt_hd_sign_review(const uint8_t *entropy,size_t entropy_len,
    const uint8_t review_id[32],bwt_hd_signatures *out);
bool bwt_hd_sign_review_passphrase(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,
    const uint8_t review_id[32],bwt_hd_signatures *out);

#endif
/* On-demand path only. Gate is mandatory and rechecks current authorization
 * after the expensive KDF and before each ECDSA operation. Public account must
 * already exist and must match the account derived from the borrowed secret.
 * Never reopens/replaces the public cache. Callback cannot reenter HD. */
/* Last synchronous authorized derivation differed from the known account. */
bool bwt_hd_sign_credential_mismatch(void);
typedef bool (*bwt_hd_authorization_gate)(void *ctx);
bool bwt_hd_sign_review_authorized(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,const uint8_t review_id[32],
    bwt_hd_signatures *out,bwt_hd_authorization_gate gate,void *ctx);
#endif

/* Platform must fill ALL bytes from a real cryptographic RNG, or return false.
 * Required by unchanged Trezor ECC coordinate blinding. Failure clears internal
 * state and aborts fail-closed; no fallback. Must not call back into this module.
 * Root must supply this strong symbol in the final firmware/host build. */
bool bwt_hd_platform_random(uint8_t *out, size_t length);
#endif
