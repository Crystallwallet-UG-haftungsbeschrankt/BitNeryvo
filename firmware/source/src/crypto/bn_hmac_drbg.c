/* Experimental HMAC_DRBG K/V operations, SP800-90Ar1 section10.1.2.
 * https://nvlpubs.nist.gov/nistpubs/SpecialPublications/NIST.SP.800-90Ar1.pdf
 * Newly written from the standard; explicit legacy ABI adapter noted below.
 */
#include "bn_hmac_drbg.h"
#include "bn_crypto_internal.h"
#include <string.h>

static int bn_drbg_parts_valid(const bn_hmac_drbg_ctx *ctx,const uint8_t *a,size_t an,const uint8_t *b,size_t bn) {
    const uint64_t limit=(UINT64_MAX>>3)-97U; /* pad+V+domain */
    return ctx!=NULL && bn_valid_bytes(a,an) && bn_valid_bytes(b,bn) &&
        bn_length_within(an,limit) && bn_length_within(bn,limit-(uint64_t)an) &&
        !bn_ranges_overlap(ctx,sizeof(*ctx),a,an) && !bn_ranges_overlap(ctx,sizeof(*ctx),b,bn);
}
static void bn_drbg_next_v(bn_hmac_drbg_ctx *ctx) {
    uint32_t block[16]={0};
    memcpy(block,ctx->v,sizeof(ctx->v));
    block[8]=UINT32_C(0x80000000); block[15]=768;
    bn_sha256_transform(ctx->idig,block,block);
    bn_sha256_transform(ctx->odig,block,ctx->v);
    bn_sha2_zero(block,sizeof(block));
}
static void bn_drbg_key_round(bn_hmac_drbg_ctx *ctx,uint8_t domain,const uint8_t *a,size_t an,const uint8_t *b,size_t bn) {
    bn_sha256_ctx sha;
    uint8_t digest[32],vbytes[32];
    for(unsigned i=0;i<8;++i) bn_put_be32(vbytes+i*4U,ctx->v[i]);
    bn_sha256_init_state(&sha,ctx->idig,512);
    bn_sha256_update(&sha,vbytes,sizeof(vbytes));
    bn_sha256_update(&sha,&domain,1);
    bn_sha256_update(&sha,a,an);
    bn_sha256_update(&sha,b,bn);
    bn_sha256_final(&sha,digest);
    bn_sha256_init_state(&sha,ctx->odig,512);
    bn_sha256_update(&sha,digest,sizeof(digest));
    bn_sha256_final(&sha,digest);
    /* All parameters are internally bounded and distinct; prepare cannot fail. */
    (void)bn_hmac256_prepare(digest,sizeof(digest),ctx->odig,ctx->idig);
    bn_sha2_zero(vbytes,sizeof(vbytes));
    bn_sha2_zero(digest,sizeof(digest));
}
static void bn_drbg_update_parts(bn_hmac_drbg_ctx *ctx,const uint8_t *a,size_t an,const uint8_t *b,size_t bn,int second) {
    bn_drbg_key_round(ctx,0,a,an,b,bn);
    bn_drbg_next_v(ctx);
    if(second) {
        bn_drbg_key_round(ctx,1,a,an,b,bn);
        bn_drbg_next_v(ctx);
    }
}
static int bn_drbg_init_mode(bn_hmac_drbg_ctx *ctx,const uint8_t *entropy,size_t en,const uint8_t *nonce,size_t nn,int legacy) {
    if(!bn_drbg_parts_valid(ctx,entropy,en,nonce,nn)) return 0;
    uint8_t key[32]={0};
    (void)bn_hmac256_prepare(key,sizeof(key),ctx->odig,ctx->idig);
    for(unsigned i=0;i<8;++i) ctx->v[i]=UINT32_C(0x01010101);
    bn_drbg_update_parts(ctx,entropy,en,nonce,nn,legacy?(en!=0):(en!=0 || nn!=0));
    bn_sha2_zero(key,sizeof(key));
    return 1;
}
int bn_hmac_drbg_init(bn_hmac_drbg_ctx *ctx,const uint8_t *entropy,size_t en,const uint8_t *nonce,size_t nn) {
    return bn_drbg_init_mode(ctx,entropy,en,nonce,nn,0);
}
int bn_hmac_drbg_legacy_init(bn_hmac_drbg_ctx *ctx,const uint8_t *entropy,size_t en,const uint8_t *nonce,size_t nn) {
    return bn_drbg_init_mode(ctx,entropy,en,nonce,nn,1);
}
int bn_hmac_drbg_reseed(bn_hmac_drbg_ctx *ctx,const uint8_t *entropy,size_t en,const uint8_t *addin,size_t an) {
    if(!bn_drbg_parts_valid(ctx,entropy,en,addin,an)) return 0;
    bn_drbg_update_parts(ctx,entropy,en,addin,an,en!=0 || an!=0);
    return 1;
}
int bn_hmac_drbg_legacy_reseed(bn_hmac_drbg_ctx *ctx,const uint8_t *entropy,size_t en,const uint8_t *addin,size_t an) {
    if(!bn_drbg_parts_valid(ctx,entropy,en,addin,an)) return 0;
    bn_drbg_update_parts(ctx,entropy,en,addin,an,en!=0);
    return 1;
}
int bn_hmac_drbg_generate(bn_hmac_drbg_ctx *ctx,uint8_t *out,size_t length) {
    if(ctx==NULL || length>BN_HMAC_DRBG_MAX_REQUEST || !bn_valid_bytes(out,length) ||
       bn_ranges_overlap(ctx,sizeof(*ctx),out,length)) return 0;
    uint8_t block[32];
    while(length!=0) {
        bn_drbg_next_v(ctx);
        for(unsigned i=0;i<8;++i) bn_put_be32(block+i*4U,ctx->v[i]);
        size_t take=length<sizeof(block)?length:sizeof(block);
        memcpy(out,block,take);
        out+=take; length-=take;
    }
    bn_drbg_update_parts(ctx,NULL,0,NULL,0,0);
    bn_sha2_zero(block,sizeof(block));
    return 1;
}
void bn_hmac_drbg_clear(bn_hmac_drbg_ctx *ctx) { if(ctx!=NULL) bn_sha2_zero(ctx,sizeof(*ctx)); }
