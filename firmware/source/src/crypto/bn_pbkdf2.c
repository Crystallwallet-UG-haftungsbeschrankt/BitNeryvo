/* Experimental PBKDF2, RFC8018 section5.2, HMAC RFC2104.
 * https://www.rfc-editor.org/rfc/rfc8018.html#section-5.2
 * New implementation with cached HMAC pad states and fixed-message compression.
 */
#include "bn_pbkdf2.h"
#include "bn_crypto_internal.h"
#include <string.h>

static void bn_pbkdf2_256_start(bn_pbkdf2_256_ctx *ctx,const uint8_t *salt,size_t saltlen,uint32_t block) {
    bn_sha256_ctx sha;
    uint8_t index[4],digest[32];
    bn_put_be32(index,block);
    bn_sha256_init(&sha);
    memcpy(sha.state,ctx->idig,sizeof(sha.state));
    sha.bitcount=512;
    bn_sha256_update(&sha,salt,saltlen);
    bn_sha256_update(&sha,index,sizeof(index));
    bn_sha256_final(&sha,digest);
    memset(ctx->g,0,sizeof(ctx->g));
    for(unsigned i=0;i<8;++i) ctx->g[i]=bn_get_be32(digest+i*4U);
    ctx->g[8]=UINT32_C(0x80000000);
    ctx->g[15]=768;
    bn_sha256_transform(ctx->odig,ctx->g,ctx->g);
    memcpy(ctx->f,ctx->g,sizeof(ctx->f));
    ctx->first=1;
    bn_sha2_zero(digest,sizeof(digest));
    bn_sha2_zero(index,sizeof(index));
}
int bn_pbkdf2_256_init(bn_pbkdf2_256_ctx *ctx,const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t block) {
    if(ctx==NULL || block==0 || !bn_valid_bytes(pass,passlen) || !bn_valid_bytes(salt,saltlen) ||
       bn_ranges_overlap(ctx,sizeof(*ctx),pass,passlen) || bn_ranges_overlap(ctx,sizeof(*ctx),salt,saltlen) || !bn_length_within(passlen,UINT64_MAX>>3) || !bn_length_within(saltlen,(UINT64_MAX>>3)-68U)) return 0;
    bn_sha2_zero(ctx,sizeof(*ctx));
    if(!bn_hmac256_prepare(pass,passlen,ctx->odig,ctx->idig)) return 0;
    bn_pbkdf2_256_start(ctx,salt,saltlen,block);
    return 1;
}
int bn_pbkdf2_256_update(bn_pbkdf2_256_ctx *ctx,uint32_t iterations) {
    if(ctx==NULL || (ctx->first!=0 && ctx->first!=1)) return 0;
    uint32_t remaining=iterations;
    if(ctx->first && remaining!=0) --remaining;
    ctx->first=0;
    while(remaining!=0) {
        bn_sha256_transform(ctx->idig,ctx->g,ctx->g);
        bn_sha256_transform(ctx->odig,ctx->g,ctx->g);
        for(unsigned i=0;i<8;++i) ctx->f[i]^=ctx->g[i];
        --remaining;
    }
    return 1;
}
int bn_pbkdf2_256_final(bn_pbkdf2_256_ctx *ctx,uint8_t *out) {
    if(ctx==NULL || (out!=NULL && bn_ranges_overlap(ctx,sizeof(*ctx),out,32))) return 0;
    if(out!=NULL) for(unsigned i=0;i<8;++i) bn_put_be32(out+i*4U,ctx->f[i]);
    bn_sha2_zero(ctx,sizeof(*ctx));
    return 1;
}
int bn_pbkdf2_256(const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t iterations,uint8_t *out,size_t length) {
    size_t blocks=length/32U+(length%32U!=0);
    if(iterations==0 || !bn_length_within(blocks,UINT32_MAX) || !bn_valid_bytes(out,length) ||
       !bn_valid_bytes(pass,passlen) || !bn_valid_bytes(salt,saltlen) ||
       bn_ranges_overlap(out,length,pass,passlen) || bn_ranges_overlap(out,length,salt,saltlen) || !bn_length_within(passlen,UINT64_MAX>>3) || !bn_length_within(saltlen,(UINT64_MAX>>3)-68U)) return 0;
    if(length==0) return 1;
    bn_pbkdf2_256_ctx ctx;
    uint8_t digest[32];
    uint32_t outer[8],inner[8];
    if(!bn_hmac256_prepare(pass,passlen,outer,inner)) return 0;
    for(size_t block=0;block<blocks;++block) {
        bn_sha2_zero(&ctx,sizeof(ctx));
        memcpy(ctx.odig,outer,sizeof(outer));
        memcpy(ctx.idig,inner,sizeof(inner));
        bn_pbkdf2_256_start(&ctx,salt,saltlen,(uint32_t)(block+1U));
        (void)bn_pbkdf2_256_update(&ctx,iterations);
        (void)bn_pbkdf2_256_final(&ctx,digest);
        size_t take=length<32U?length:32U;
        memcpy(out,digest,take);
        out+=take; length-=take;
    }
    bn_sha2_zero(outer,sizeof(outer));
    bn_sha2_zero(inner,sizeof(inner));
    bn_sha2_zero(digest,sizeof(digest));
    return 1;
}

static void bn_pbkdf2_512_start(bn_pbkdf2_512_ctx *ctx,const uint8_t *salt,size_t saltlen,uint32_t block) {
    bn_sha512_ctx sha;
    uint8_t index[4],digest[64];
    bn_put_be32(index,block);
    bn_sha512_init(&sha);
    memcpy(sha.state,ctx->idig,sizeof(sha.state));
    sha.bitcount[0]=1024;
    bn_sha512_update(&sha,salt,saltlen);
    bn_sha512_update(&sha,index,sizeof(index));
    bn_sha512_final(&sha,digest);
    memset(ctx->g,0,sizeof(ctx->g));
    for(unsigned i=0;i<8;++i) ctx->g[i]=bn_get_be64(digest+i*8U);
    ctx->g[8]=UINT64_C(0x8000000000000000);
    ctx->g[15]=1536;
    bn_sha512_transform(ctx->odig,ctx->g,ctx->g);
    memcpy(ctx->f,ctx->g,sizeof(ctx->f));
    ctx->first=1;
    bn_sha2_zero(digest,sizeof(digest));
    bn_sha2_zero(index,sizeof(index));
}
int bn_pbkdf2_512_init(bn_pbkdf2_512_ctx *ctx,const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t block) {
    if(ctx==NULL || block==0 || !bn_valid_bytes(pass,passlen) || !bn_valid_bytes(salt,saltlen) ||
       bn_ranges_overlap(ctx,sizeof(*ctx),pass,passlen) || bn_ranges_overlap(ctx,sizeof(*ctx),salt,saltlen)) return 0;
    bn_sha2_zero(ctx,sizeof(*ctx));
    if(!bn_hmac512_prepare(pass,passlen,ctx->odig,ctx->idig)) return 0;
    bn_pbkdf2_512_start(ctx,salt,saltlen,block);
    return 1;
}
int bn_pbkdf2_512_update(bn_pbkdf2_512_ctx *ctx,uint32_t iterations) {
    if(ctx==NULL || (ctx->first!=0 && ctx->first!=1)) return 0;
    uint32_t remaining=iterations;
    if(ctx->first && remaining!=0) --remaining;
    ctx->first=0;
    while(remaining!=0) {
        bn_sha512_transform(ctx->idig,ctx->g,ctx->g);
        bn_sha512_transform(ctx->odig,ctx->g,ctx->g);
        for(unsigned i=0;i<8;++i) ctx->f[i]^=ctx->g[i];
        --remaining;
    }
    return 1;
}
int bn_pbkdf2_512_final(bn_pbkdf2_512_ctx *ctx,uint8_t *out) {
    if(ctx==NULL || (out!=NULL && bn_ranges_overlap(ctx,sizeof(*ctx),out,64))) return 0;
    if(out!=NULL) for(unsigned i=0;i<8;++i) bn_put_be64(out+i*8U,ctx->f[i]);
    bn_sha2_zero(ctx,sizeof(*ctx));
    return 1;
}
int bn_pbkdf2_512(const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t iterations,uint8_t *out,size_t length) {
    size_t blocks=length/64U+(length%64U!=0);
    if(iterations==0 || !bn_length_within(blocks,UINT32_MAX) || !bn_valid_bytes(out,length) ||
       !bn_valid_bytes(pass,passlen) || !bn_valid_bytes(salt,saltlen) ||
       bn_ranges_overlap(out,length,pass,passlen) || bn_ranges_overlap(out,length,salt,saltlen)) return 0;
    if(length==0) return 1;
    bn_pbkdf2_512_ctx ctx;
    uint8_t digest[64];
    uint64_t outer[8],inner[8];
    if(!bn_hmac512_prepare(pass,passlen,outer,inner)) return 0;
    for(size_t block=0;block<blocks;++block) {
        bn_sha2_zero(&ctx,sizeof(ctx));
        memcpy(ctx.odig,outer,sizeof(outer));
        memcpy(ctx.idig,inner,sizeof(inner));
        bn_pbkdf2_512_start(&ctx,salt,saltlen,(uint32_t)(block+1U));
        (void)bn_pbkdf2_512_update(&ctx,iterations);
        (void)bn_pbkdf2_512_final(&ctx,digest);
        size_t take=length<64U?length:64U;
        memcpy(out,digest,take);
        out+=take; length-=take;
    }
    bn_sha2_zero(outer,sizeof(outer));
    bn_sha2_zero(inner,sizeof(inner));
    bn_sha2_zero(digest,sizeof(digest));
    return 1;
}

