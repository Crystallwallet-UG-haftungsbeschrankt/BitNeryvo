#ifndef BN_HMAC_H
#define BN_HMAC_H
#include "bn_sha2.h"
/* Checked experimental RFC2104 HMAC. Return 1 success / 0 invalid arguments.
 * Invalid calls preserve context and output. Valid initialized contexts and
 * valid address ranges are caller preconditions. NULL data only for length0.
 * Context must not overlap inputs/output. Raw output may overlap key/message.
 * Final(NULL output) discards and wipes context. No use after Final until Init.
 */
typedef struct { uint8_t opad[64]; bn_sha256_ctx sha; } bn_hmac256_ctx;
typedef struct { uint8_t opad[128]; bn_sha512_ctx sha; } bn_hmac512_ctx;
int bn_hmac256_init(bn_hmac256_ctx *,const uint8_t *,size_t);
int bn_hmac256_update(bn_hmac256_ctx *,const uint8_t *,size_t);
int bn_hmac256_final(bn_hmac256_ctx *,uint8_t out[32]);
int bn_hmac256_raw(const uint8_t *,size_t,const uint8_t *,size_t,uint8_t out[32]);
int bn_hmac256_prepare(const uint8_t *,size_t,uint32_t outer[8],uint32_t inner[8]);
int bn_hmac512_init(bn_hmac512_ctx *,const uint8_t *,size_t);
int bn_hmac512_update(bn_hmac512_ctx *,const uint8_t *,size_t);
int bn_hmac512_final(bn_hmac512_ctx *,uint8_t out[64]);
int bn_hmac512_raw(const uint8_t *,size_t,const uint8_t *,size_t,uint8_t out[64]);
int bn_hmac512_prepare(const uint8_t *,size_t,uint64_t outer[8],uint64_t inner[8]);
#endif
