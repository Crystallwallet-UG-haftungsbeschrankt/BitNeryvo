#ifndef BN_HMAC_DRBG_H
#define BN_HMAC_DRBG_H
#include "bn_hmac.h"
#define BN_HMAC_DRBG_MAX_REQUEST 65536U
/* SP800-90Ar1 section10.1.2 K/V engine, NOT a complete validated DRBG service.
 * Prepared HMAC key states replace raw K. v contains 8 numerical BE words.
 * Entropy assessment, reseed counter/policy and prediction resistance remain
 * caller responsibilities. No added entropy source or automatic reseed.
 * Checked calls return1/0; invalid arguments preserve state/output. Context
 * must not overlap input/output. NULL bytes only when length0.
 * generate(0) updates state, matching the legacy ABI. Requests >65536 rejected.
 */
typedef struct { uint32_t odig[8],idig[8],v[8]; } bn_hmac_drbg_ctx;
int bn_hmac_drbg_init(bn_hmac_drbg_ctx *,const uint8_t *,size_t,const uint8_t *,size_t);
int bn_hmac_drbg_reseed(bn_hmac_drbg_ctx *,const uint8_t *,size_t,const uint8_t *,size_t);
int bn_hmac_drbg_generate(bn_hmac_drbg_ctx *,uint8_t *,size_t);
void bn_hmac_drbg_clear(bn_hmac_drbg_ctx *);
/* ONLY the old ABI's compatibility path: when entropy length is zero, omit
 * Update's second round even if nonce/additional input is nonempty. This
 * behavior differs from the standard API above and is deliberately named. */
int bn_hmac_drbg_legacy_init(bn_hmac_drbg_ctx *,const uint8_t *,size_t,const uint8_t *,size_t);
int bn_hmac_drbg_legacy_reseed(bn_hmac_drbg_ctx *,const uint8_t *,size_t,const uint8_t *,size_t);
#endif
