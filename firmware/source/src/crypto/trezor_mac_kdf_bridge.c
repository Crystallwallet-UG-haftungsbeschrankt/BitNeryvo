/* Thin experimental ABI adapter: unchanged vendor declarations, own kernels.
 * Invalid void-ABI arguments fail closed via abort, never a successful return
 * with stale output. No structure punning; fields are copied explicitly.
 */
#include "bn_hmac.h"
#include "bn_pbkdf2.h"
#include "bn_hmac_drbg.h"
#include "bn_crypto_internal.h"
#include "hmac.h"
#include "pbkdf2.h"
#include "hmac_drbg.h"
#include <stdlib.h>
#include <string.h>
static void bn_bridge_require(int valid) { if(!valid) abort(); }

static void bn_bridge_hmac256_import(bn_hmac256_ctx *to,const HMAC_SHA256_CTX *from) {
    memcpy(to->opad,from->o_key_pad,sizeof(to->opad));
    memcpy(to->sha.state,from->ctx.state,sizeof(to->sha.state));
    to->sha.bitcount=from->ctx.bitcount;
    memset(to->sha.buffer,0,sizeof(to->sha.buffer));
    memcpy(to->sha.buffer,from->ctx.buffer,(size_t)((from->ctx.bitcount>>3)&63U));
}
static void bn_bridge_hmac256_export(HMAC_SHA256_CTX *to,const bn_hmac256_ctx *from) {
    memset(to,0,sizeof(*to));
    memcpy(to->o_key_pad,from->opad,sizeof(from->opad));
    memcpy(to->ctx.state,from->sha.state,sizeof(from->sha.state));
    to->ctx.bitcount=from->sha.bitcount;
    memcpy(to->ctx.buffer,from->sha.buffer,sizeof(from->sha.buffer));
}
void hmac_sha256_Init(HMAC_SHA256_CTX *ctx,const uint8_t *key,uint32_t length) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),key,length));
    bn_hmac256_ctx own;
    bn_bridge_require(bn_hmac256_init(&own,key,length));
    bn_bridge_hmac256_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void hmac_sha256_Update(HMAC_SHA256_CTX *ctx,const uint8_t *data,uint32_t length) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),data,length));
    bn_hmac256_ctx own;
    bn_bridge_hmac256_import(&own,ctx);
    bn_bridge_require(bn_hmac256_update(&own,data,length));
    bn_bridge_hmac256_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void hmac_sha256_Final(HMAC_SHA256_CTX *ctx,uint8_t *out) {
    bn_bridge_require(ctx!=NULL && (out==NULL || !bn_ranges_overlap(ctx,sizeof(*ctx),out,32)));
    bn_hmac256_ctx own;
    bn_bridge_hmac256_import(&own,ctx);
    bn_bridge_require(bn_hmac256_final(&own,out));
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void hmac_sha256(const uint8_t *key,uint32_t keylen,const uint8_t *data,uint32_t length,uint8_t *out) {
    bn_bridge_require(bn_hmac256_raw(key,keylen,data,length,out));
}
void hmac_sha256_prepare(const uint8_t *key,uint32_t length,uint32_t *outer,uint32_t *inner) {
    bn_bridge_require(bn_hmac256_prepare(key,length,outer,inner));
}
static void bn_bridge_pbkdf256_import(bn_pbkdf2_256_ctx *to,const PBKDF2_HMAC_SHA256_CTX *from) {
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memcpy(to->f,from->f,sizeof(to->f));
    memcpy(to->g,from->g,sizeof(to->g));
    to->first=from->first;
}
static void bn_bridge_pbkdf256_export(PBKDF2_HMAC_SHA256_CTX *to,const bn_pbkdf2_256_ctx *from) {
    memset(to,0,sizeof(*to));
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memcpy(to->f,from->f,sizeof(to->f));
    memcpy(to->g,from->g,sizeof(to->g));
    to->first=from->first;
}
void pbkdf2_hmac_sha256_Init(PBKDF2_HMAC_SHA256_CTX *ctx,const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t block) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),pass,passlen) && !bn_ranges_overlap(ctx,sizeof(*ctx),salt,saltlen));
    bn_pbkdf2_256_ctx own;
    bn_bridge_require(bn_pbkdf2_256_init(&own,pass,passlen,salt,saltlen,block));
    bn_bridge_pbkdf256_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void pbkdf2_hmac_sha256_Update(PBKDF2_HMAC_SHA256_CTX *ctx,uint32_t iterations) {
    bn_bridge_require(ctx!=NULL);
    bn_pbkdf2_256_ctx own;
    bn_bridge_pbkdf256_import(&own,ctx);
    bn_bridge_require(bn_pbkdf2_256_update(&own,iterations));
    bn_bridge_pbkdf256_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void pbkdf2_hmac_sha256_Final(PBKDF2_HMAC_SHA256_CTX *ctx,uint8_t *out) {
    bn_bridge_require(ctx!=NULL && (out==NULL || !bn_ranges_overlap(ctx,sizeof(*ctx),out,32)));
    bn_pbkdf2_256_ctx own;
    bn_bridge_pbkdf256_import(&own,ctx);
    bn_bridge_require(bn_pbkdf2_256_final(&own,out));
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void pbkdf2_hmac_sha256(const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t iterations,uint8_t *out,size_t length) {
    bn_bridge_require(bn_pbkdf2_256(pass,passlen,salt,saltlen,iterations,out,length));
}

static void bn_bridge_hmac512_import(bn_hmac512_ctx *to,const HMAC_SHA512_CTX *from) {
    memcpy(to->opad,from->o_key_pad,sizeof(to->opad));
    memcpy(to->sha.state,from->ctx.state,sizeof(to->sha.state));
    memcpy(to->sha.bitcount,from->ctx.bitcount,sizeof(to->sha.bitcount));
    memset(to->sha.buffer,0,sizeof(to->sha.buffer));
    memcpy(to->sha.buffer,from->ctx.buffer,(size_t)((from->ctx.bitcount[0]>>3)&127U));
}
static void bn_bridge_hmac512_export(HMAC_SHA512_CTX *to,const bn_hmac512_ctx *from) {
    memset(to,0,sizeof(*to));
    memcpy(to->o_key_pad,from->opad,sizeof(from->opad));
    memcpy(to->ctx.state,from->sha.state,sizeof(from->sha.state));
    memcpy(to->ctx.bitcount,from->sha.bitcount,sizeof(from->sha.bitcount));
    memcpy(to->ctx.buffer,from->sha.buffer,sizeof(from->sha.buffer));
}
void hmac_sha512_Init(HMAC_SHA512_CTX *ctx,const uint8_t *key,uint32_t length) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),key,length));
    bn_hmac512_ctx own;
    bn_bridge_require(bn_hmac512_init(&own,key,length));
    bn_bridge_hmac512_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void hmac_sha512_Update(HMAC_SHA512_CTX *ctx,const uint8_t *data,uint32_t length) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),data,length));
    bn_hmac512_ctx own;
    bn_bridge_hmac512_import(&own,ctx);
    bn_bridge_require(bn_hmac512_update(&own,data,length));
    bn_bridge_hmac512_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void hmac_sha512_Final(HMAC_SHA512_CTX *ctx,uint8_t *out) {
    bn_bridge_require(ctx!=NULL && (out==NULL || !bn_ranges_overlap(ctx,sizeof(*ctx),out,64)));
    bn_hmac512_ctx own;
    bn_bridge_hmac512_import(&own,ctx);
    bn_bridge_require(bn_hmac512_final(&own,out));
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void hmac_sha512(const uint8_t *key,uint32_t keylen,const uint8_t *data,uint32_t length,uint8_t *out) {
    bn_bridge_require(bn_hmac512_raw(key,keylen,data,length,out));
}
void hmac_sha512_prepare(const uint8_t *key,uint32_t length,uint64_t *outer,uint64_t *inner) {
    bn_bridge_require(bn_hmac512_prepare(key,length,outer,inner));
}
static void bn_bridge_pbkdf512_import(bn_pbkdf2_512_ctx *to,const PBKDF2_HMAC_SHA512_CTX *from) {
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memcpy(to->f,from->f,sizeof(to->f));
    memcpy(to->g,from->g,sizeof(to->g));
    to->first=from->first;
}
static void bn_bridge_pbkdf512_export(PBKDF2_HMAC_SHA512_CTX *to,const bn_pbkdf2_512_ctx *from) {
    memset(to,0,sizeof(*to));
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memcpy(to->f,from->f,sizeof(to->f));
    memcpy(to->g,from->g,sizeof(to->g));
    to->first=from->first;
}
void pbkdf2_hmac_sha512_Init(PBKDF2_HMAC_SHA512_CTX *ctx,const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t block) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),pass,passlen) && !bn_ranges_overlap(ctx,sizeof(*ctx),salt,saltlen));
    bn_pbkdf2_512_ctx own;
    bn_bridge_require(bn_pbkdf2_512_init(&own,pass,passlen,salt,saltlen,block));
    bn_bridge_pbkdf512_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void pbkdf2_hmac_sha512_Update(PBKDF2_HMAC_SHA512_CTX *ctx,uint32_t iterations) {
    bn_bridge_require(ctx!=NULL);
    bn_pbkdf2_512_ctx own;
    bn_bridge_pbkdf512_import(&own,ctx);
    bn_bridge_require(bn_pbkdf2_512_update(&own,iterations));
    bn_bridge_pbkdf512_export(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void pbkdf2_hmac_sha512_Final(PBKDF2_HMAC_SHA512_CTX *ctx,uint8_t *out) {
    bn_bridge_require(ctx!=NULL && (out==NULL || !bn_ranges_overlap(ctx,sizeof(*ctx),out,64)));
    bn_pbkdf2_512_ctx own;
    bn_bridge_pbkdf512_import(&own,ctx);
    bn_bridge_require(bn_pbkdf2_512_final(&own,out));
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void pbkdf2_hmac_sha512(const uint8_t *pass,size_t passlen,const uint8_t *salt,size_t saltlen,uint32_t iterations,uint8_t *out,size_t length) {
    bn_bridge_require(bn_pbkdf2_512(pass,passlen,salt,saltlen,iterations,out,length));
}

static void bn_bridge_drbg_import(bn_hmac_drbg_ctx *to,const HMAC_DRBG_CTX *from) {
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memcpy(to->v,from->v,sizeof(to->v));
}
static void bn_bridge_drbg_export(HMAC_DRBG_CTX *to,const bn_hmac_drbg_ctx *from) {
    memcpy(to->odig,from->odig,sizeof(to->odig));
    memcpy(to->idig,from->idig,sizeof(to->idig));
    memset(to->v,0,sizeof(to->v));
    memcpy(to->v,from->v,sizeof(from->v));
    to->v[8]=UINT32_C(0x80000000); to->v[15]=768;
}
void hmac_drbg_init(HMAC_DRBG_CTX *ctx,const uint8_t *entropy,size_t en,const uint8_t *nonce,size_t nn) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),entropy,en) && !bn_ranges_overlap(ctx,sizeof(*ctx),nonce,nn));
    bn_hmac_drbg_ctx own;
    bn_bridge_require(bn_hmac_drbg_legacy_init(&own,entropy,en,nonce,nn));
    bn_bridge_drbg_export(ctx,&own);
    bn_hmac_drbg_clear(&own);
}
void hmac_drbg_reseed(HMAC_DRBG_CTX *ctx,const uint8_t *entropy,size_t en,const uint8_t *addin,size_t an) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),entropy,en) && !bn_ranges_overlap(ctx,sizeof(*ctx),addin,an));
    bn_hmac_drbg_ctx own;
    bn_bridge_drbg_import(&own,ctx);
    bn_bridge_require(bn_hmac_drbg_legacy_reseed(&own,entropy,en,addin,an));
    bn_bridge_drbg_export(ctx,&own);
    bn_hmac_drbg_clear(&own);
}
void hmac_drbg_generate(HMAC_DRBG_CTX *ctx,uint8_t *out,size_t length) {
    bn_bridge_require(ctx!=NULL && !bn_ranges_overlap(ctx,sizeof(*ctx),out,length));
    bn_hmac_drbg_ctx own;
    bn_bridge_drbg_import(&own,ctx);
    bn_bridge_require(bn_hmac_drbg_generate(&own,out,length));
    bn_bridge_drbg_export(ctx,&own);
    bn_hmac_drbg_clear(&own);
}

