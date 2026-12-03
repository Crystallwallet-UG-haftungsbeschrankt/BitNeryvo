#ifndef BN_PBKDF2_H
#define BN_PBKDF2_H
#include "bn_hmac.h"
/* Experimental RFC8018 PBKDF2. 1 success, 0 invalid; invalid calls preserve
 * state/output. Init computes U1. First Update(n) performs max(n-1,0) further
 * iterations, later Update(n) performs n. Update(0) consumes the first flag,
 * matching the existing incremental ABI. Init+Final therefore returns U1.
 * One-shot rejects iterations==0 and output beyond (2^32-1)*digest bytes.
 * keylen==0 is a successful no-op for otherwise valid arguments.
 * Context/input/output must not overlap. Final(NULL) discards and wipes.
 */

typedef struct { uint32_t odig[8],idig[8],f[8],g[16]; char first; } bn_pbkdf2_256_ctx;
int bn_pbkdf2_256_init(bn_pbkdf2_256_ctx *,const uint8_t *,size_t,const uint8_t *,size_t,uint32_t);
int bn_pbkdf2_256_update(bn_pbkdf2_256_ctx *,uint32_t);
int bn_pbkdf2_256_final(bn_pbkdf2_256_ctx *,uint8_t *);
int bn_pbkdf2_256(const uint8_t *,size_t,const uint8_t *,size_t,uint32_t,uint8_t *,size_t);

typedef struct { uint64_t odig[8],idig[8],f[8],g[16]; char first; } bn_pbkdf2_512_ctx;
int bn_pbkdf2_512_init(bn_pbkdf2_512_ctx *,const uint8_t *,size_t,const uint8_t *,size_t,uint32_t);
int bn_pbkdf2_512_update(bn_pbkdf2_512_ctx *,uint32_t);
int bn_pbkdf2_512_final(bn_pbkdf2_512_ctx *,uint8_t *);
int bn_pbkdf2_512(const uint8_t *,size_t,const uint8_t *,size_t,uint32_t,uint8_t *,size_t);

#endif

