#ifndef BWT_WALLET_PSBT_REVIEW_H
#define BWT_WALLET_PSBT_REVIEW_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BWT_PSBT_MAX_BYTES 16384u
#define BWT_PSBT_MAX_INPUTS 4u
#define BWT_PSBT_MAX_OUTPUTS 8u
#define BWT_PSBT_ADDRESS_CAPACITY 76u
#define BWT_PSBT_TPUB_CAPACITY 113u
#define BWT_PSBT_MAX_INDEX 999999u
#define BWT_PSBT_MAX_FEE_SAT UINT64_C(100000)
#define BWT_PSBT_MAX_RATE_SAT_VBYTE 100u

typedef enum {
    BWT_PSBT_OK=0, BWT_PSBT_BAD_ARGUMENT, BWT_PSBT_LIMIT,
    BWT_PSBT_ENCODING, BWT_PSBT_DUPLICATE, BWT_PSBT_UNSUPPORTED,
    BWT_PSBT_ACCOUNT, BWT_PSBT_ORIGIN, BWT_PSBT_UTXO_REQUIRED,
    BWT_PSBT_UTXO_MISMATCH, BWT_PSBT_AMOUNT, BWT_PSBT_FEE_POLICY
} bwt_psbt_result;
typedef enum {
    BWT_PSBT_RECIPIENT=0, BWT_PSBT_OWN_RECEIVE, BWT_PSBT_CHANGE
} bwt_psbt_output_kind;
typedef struct {
    uint64_t value_sat;
    uint32_t branch,index,sequence,prev_index;
    uint8_t prev_txid[32]; /* Display order (most significant byte first). */
    uint8_t pubkey[33],sighash_all[32]; /* BIP143 digest, NOT a signature. */
} bwt_psbt_input_review;
typedef struct {
    uint64_t value_sat;
    bwt_psbt_output_kind kind;
    uint32_t branch,index; /* UINT32_MAX when origin absent (recipient). */
    uint8_t script[22];
    char address[BWT_PSBT_ADDRESS_CAPACITY];
} bwt_psbt_output_review;
typedef struct {
    uint8_t psbt_sha256[32],review_id[32];
    uint8_t input_count,output_count;
    bool replaceable; /* Any sequence < 0xfffffffe. */
    uint32_t tx_version,locktime,unsigned_bytes;
    uint32_t fee_rate_upper_sat_vbyte; /* Conservative bound, NOT actual size. */
    uint64_t input_sat,output_sat,recipient_sat,change_sat,fee_sat;
    bwt_psbt_input_review inputs[BWT_PSBT_MAX_INPUTS];
    bwt_psbt_output_review outputs[BWT_PSBT_MAX_OUTPUTS];
} bwt_psbt_review;

/* REVIEW ONLY. No signing, approval ticket, private key or real seed API.
 * Serialized Secure caller only; never expose these pointer APIs to NS/USB.
 * The raw mainnet xpub and raw four-byte master fingerprint MUST originate from the local
 * trusted BIP84 account m/84'/0'/0', never from a host-provided descriptor.
 * Mainnet context is local policy: Bitcoin transactions do not encode a network.
 * Only PSBTv0, all inputs owned P2WPKH, SIGHASH_ALL, P2WPKH outputs accepted.
 * Optional single GLOBAL_XPUB must byte-match the local mainnet account and
 * its exact fingerprint/84h/0h/0h origin; it never overrides local authority.
 * Full non_witness_utxo required per input; txid and output checked. Optional
 * witness_utxo must agree. This proves neither chain inclusion nor unspentness.
 * Exact public input bytes are copied before parsing and retained immutably.
 * Every open invalidates the previous review, including failed attempts.
 * Input/account/output buffers must be valid, sized and non-overlapping.
 * Hard fee policy: <=100000sat, <=5% of inputs, and conservative rate <=100sat/vB.
 * A successful review is NOT authorization to sign. All outputs, fees,
 * replaceability and locktime still require a separate physical user review. */
bwt_psbt_result bwt_psbt_review_open(const uint8_t *psbt,size_t length,
    const char *local_account_tpub,const uint8_t local_master_fingerprint[4],
    bwt_psbt_review *out);
bool bwt_psbt_review_get(bwt_psbt_review *out);
/* Compare the complete immutable review with a Secure-owned trusted snapshot;
 * equivalent to get+memcmp without a second 1600-byte copy. Not authorization.
 * The exact PSBT byte hash is separately checked by review_size before signing. */
bool bwt_psbt_review_matches(const bwt_psbt_review *trusted);
/* Copy the exact reviewed public PSBT only when the binding ID still matches.
 * Too-small/invalid requests fail and clear the supplied output/length. */
bool bwt_psbt_review_copy(const uint8_t review_id[32],uint8_t *out,
    size_t capacity,size_t *length);
/* Secure serialized signing adapter only. size rechecks the snapshot hash;
 * read copies a bounded slice without exposing a pointer to internal state.
 * No mutation/open/clear may occur between these operations. All output buffers
 * must be Secure and disjoint from parser state. No authorization is implied. */
bool bwt_psbt_review_size(const uint8_t review_id[32],size_t *length);
bool bwt_psbt_review_read(const uint8_t review_id[32],size_t offset,
    uint8_t *out,size_t count);
void bwt_psbt_review_clear(void);
#endif
