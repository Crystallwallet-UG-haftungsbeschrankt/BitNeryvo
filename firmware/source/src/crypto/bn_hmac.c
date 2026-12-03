/* Experimental RFC2104 HMAC over the frozen own SHA-2 core.
 * Specification: https://www.rfc-editor.org/rfc/rfc2104.html sections 2,4.
 * New implementation; vendor files used only to determine bridge contracts.
 */
#include "bn_hmac.h"
#include "bn_crypto_internal.h"
#include <string.h>

int bn_hmac256_init(bn_hmac256_ctx *ctx,const uint8_t *key,size_t length) {
    if (ctx==NULL || !bn_valid_bytes(key,length) ||
        bn_ranges_overlap(ctx,sizeof(*ctx),key,length) || !bn_length_within(length,UINT64_MAX>>3)) return 0;
    uint8_t pad[64]={0};
    if (length>64) bn_sha256_raw(key,length,pad);
    else if (length!=0) memcpy(pad,key,length);
    for (unsigned i=0;i<64;++i) { ctx->opad[i]=pad[i]^0x5cU; pad[i]^=0x36U; }
    bn_sha256_init(&ctx->sha);
    bn_sha256_update(&ctx->sha,pad,sizeof(pad));
    bn_sha2_zero(pad,sizeof(pad));
    return 1;
}
int bn_hmac256_update(bn_hmac256_ctx *ctx,const uint8_t *data,size_t length) {
    if (ctx==NULL || !bn_valid_bytes(data,length) ||
        bn_ranges_overlap(ctx,sizeof(*ctx),data,length) || (uint64_t)length>((UINT64_MAX-ctx->sha.bitcount)>>3)) return 0;
    bn_sha256_update(&ctx->sha,data,length);
    return 1;
}
int bn_hmac256_final(bn_hmac256_ctx *ctx,uint8_t out[32]) {
    if (ctx==NULL || (out!=NULL && bn_ranges_overlap(ctx,sizeof(*ctx),out,32))) return 0;
    if (out!=NULL) {
        uint8_t inner[32];
        bn_sha256_final(&ctx->sha,inner);
        bn_sha256_init(&ctx->sha);
        bn_sha256_update(&ctx->sha,ctx->opad,sizeof(ctx->opad));
        bn_sha256_update(&ctx->sha,inner,sizeof(inner));
        bn_sha256_final(&ctx->sha,out);
        bn_sha2_zero(inner,sizeof(inner));
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
    return 1;
}
int bn_hmac256_raw(const uint8_t *key,size_t keylen,const uint8_t *data,size_t length,uint8_t out[32]) {
    if (out==NULL || !bn_valid_bytes(key,keylen) || !bn_valid_bytes(data,length) || !bn_length_within(keylen,UINT64_MAX>>3) || !bn_length_within(length,(UINT64_MAX>>3)-64U)) return 0;
    bn_hmac256_ctx ctx;
    int ok=bn_hmac256_init(&ctx,key,keylen);
    if (ok) ok=bn_hmac256_update(&ctx,data,length);
    if (ok) ok=bn_hmac256_final(&ctx,out);
    bn_sha2_zero(&ctx,sizeof(ctx));
    return ok;
}
int bn_hmac256_prepare(const uint8_t *key,size_t length,uint32_t outer[8],uint32_t inner[8]) {
    if (outer==NULL || inner==NULL || !bn_valid_bytes(key,length) ||
        bn_ranges_overlap(outer,32,inner,32) || !bn_length_within(length,UINT64_MAX>>3)) return 0;
    bn_hmac256_ctx ctx;
    if (!bn_hmac256_init(&ctx,key,length)) return 0;
    uint32_t in[8];
    memcpy(in,ctx.sha.state,sizeof(in));
    bn_sha256_init(&ctx.sha);
    bn_sha256_update(&ctx.sha,ctx.opad,sizeof(ctx.opad));
    memcpy(outer,ctx.sha.state,32);
    memcpy(inner,in,32);
    bn_sha2_zero(in,sizeof(in));
    bn_sha2_zero(&ctx,sizeof(ctx));
    return 1;
}

int bn_hmac512_init(bn_hmac512_ctx *ctx,const uint8_t *key,size_t length) {
    if (ctx==NULL || !bn_valid_bytes(key,length) ||
        bn_ranges_overlap(ctx,sizeof(*ctx),key,length)) return 0;
    uint8_t pad[128]={0};
    if (length>128) bn_sha512_raw(key,length,pad);
    else if (length!=0) memcpy(pad,key,length);
    for (unsigned i=0;i<128;++i) { ctx->opad[i]=pad[i]^0x5cU; pad[i]^=0x36U; }
    bn_sha512_init(&ctx->sha);
    bn_sha512_update(&ctx->sha,pad,sizeof(pad));
    bn_sha2_zero(pad,sizeof(pad));
    return 1;
}
int bn_hmac512_update(bn_hmac512_ctx *ctx,const uint8_t *data,size_t length) {
    if (ctx==NULL || !bn_valid_bytes(data,length) ||
        bn_ranges_overlap(ctx,sizeof(*ctx),data,length)) return 0;
    uint64_t lowadd=(uint64_t)length<<3;
    uint64_t highadd=((uint64_t)length>>61)+(uint64_t)(ctx->sha.bitcount[0]>UINT64_MAX-lowadd);
    if(ctx->sha.bitcount[1]>UINT64_MAX-highadd) return 0;
    bn_sha512_update(&ctx->sha,data,length);
    return 1;
}
int bn_hmac512_final(bn_hmac512_ctx *ctx,uint8_t out[64]) {
    if (ctx==NULL || (out!=NULL && bn_ranges_overlap(ctx,sizeof(*ctx),out,64))) return 0;
    if (out!=NULL) {
        uint8_t inner[64];
        bn_sha512_final(&ctx->sha,inner);
        bn_sha512_init(&ctx->sha);
        bn_sha512_update(&ctx->sha,ctx->opad,sizeof(ctx->opad));
        bn_sha512_update(&ctx->sha,inner,sizeof(inner));
        bn_sha512_final(&ctx->sha,out);
        bn_sha2_zero(inner,sizeof(inner));
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
    return 1;
}
int bn_hmac512_raw(const uint8_t *key,size_t keylen,const uint8_t *data,size_t length,uint8_t out[64]) {
    if (out==NULL || !bn_valid_bytes(key,keylen) || !bn_valid_bytes(data,length)) return 0;
    bn_hmac512_ctx ctx;
    int ok=bn_hmac512_init(&ctx,key,keylen);
    if (ok) ok=bn_hmac512_update(&ctx,data,length);
    if (ok) ok=bn_hmac512_final(&ctx,out);
    bn_sha2_zero(&ctx,sizeof(ctx));
    return ok;
}
int bn_hmac512_prepare(const uint8_t *key,size_t length,uint64_t outer[8],uint64_t inner[8]) {
    if (outer==NULL || inner==NULL || !bn_valid_bytes(key,length) ||
        bn_ranges_overlap(outer,64,inner,64)) return 0;
    bn_hmac512_ctx ctx;
    if (!bn_hmac512_init(&ctx,key,length)) return 0;
    uint64_t in[8];
    memcpy(in,ctx.sha.state,sizeof(in));
    bn_sha512_init(&ctx.sha);
    bn_sha512_update(&ctx.sha,ctx.opad,sizeof(ctx.opad));
    memcpy(outer,ctx.sha.state,64);
    memcpy(inner,in,64);
    bn_sha2_zero(in,sizeof(in));
    bn_sha2_zero(&ctx,sizeof(ctx));
    return 1;
}

