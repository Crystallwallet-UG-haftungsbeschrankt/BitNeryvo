#ifndef BN_SHA2_H
#define BN_SHA2_H

#include <stddef.h>
#include <stdint.h>

/* Experimental byte-oriented SHA-2, specified by FIPS 180-4.
 * No allocation; callers supply valid context/output storage. Input may be
 * NULL only for length zero. Input/output of raw() may overlap. Context must
 * not overlap input/output. Final(NULL output) only erases the context.
 * Total message length must remain below the standard's 2^64/2^128 bit limit.
 * There is no runtime error/status channel in this ABI.
 */
typedef struct {
    uint32_t state[8];
    uint64_t bitcount;
    uint8_t buffer[64];
} bn_sha256_ctx;

typedef struct {
    uint64_t state[8];
    uint64_t bitcount[2]; /* [0] low, [1] high */
    uint8_t buffer[128];
} bn_sha512_ctx;

extern const uint32_t bn_sha256_iv[8];
extern const uint64_t bn_sha512_iv[8];

void bn_sha2_zero(void *storage, size_t length);
void bn_sha256_init(bn_sha256_ctx *ctx);
/* A resumed midstate requires a block-aligned bitcount; no partial bytes are
 * supplied by this API. state may be ctx->state. */
void bn_sha256_init_state(bn_sha256_ctx *ctx, const uint32_t state[8], uint64_t bitcount);
void bn_sha256_update(bn_sha256_ctx *ctx, const uint8_t *data, size_t length);
void bn_sha256_final(bn_sha256_ctx *ctx, uint8_t digest[32]);
void bn_sha256_raw(const uint8_t *data, size_t length, uint8_t digest[32]);
void bn_sha512_init(bn_sha512_ctx *ctx);
void bn_sha512_update(bn_sha512_ctx *ctx, const uint8_t *data, size_t length);
void bn_sha512_final(bn_sha512_ctx *ctx, uint8_t digest[64]);
void bn_sha512_raw(const uint8_t *data, size_t length, uint8_t digest[64]);
void bn_sha384_raw(const uint8_t *data, size_t length, uint8_t digest[48]);

/* Compress one block of numerical host-order words (BE words already parsed).
 * All input words are consumed before output is written: out may alias state
 * or block, including the PBKDF2 in-place block/output pattern. */
void bn_sha256_transform(const uint32_t state[8], const uint32_t block[16], uint32_t out[8]);
void bn_sha512_transform(const uint64_t state[8], const uint64_t block[16], uint64_t out[8]);

#endif
