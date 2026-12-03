/* BitNeryvo experimental SHA-2 implementation, 2026.
 * Algorithm, IVs and round constants: NIST FIPS 180-4, sections 4-6.
 * https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.180-4.pdf
 * Written against the specification; not a renamed vendor implementation.
 * Not audited, certified, or approved for production secret handling.
 */
#include "bn_sha2.h"
#include <string.h>

const uint32_t bn_sha256_iv[8] = {
    0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
    0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U
};
const uint64_t bn_sha512_iv[8] = {
    UINT64_C(0x6a09e667f3bcc908), UINT64_C(0xbb67ae8584caa73b),
    UINT64_C(0x3c6ef372fe94f82b), UINT64_C(0xa54ff53a5f1d36f1),
    UINT64_C(0x510e527fade682d1), UINT64_C(0x9b05688c2b3e6c1f),
    UINT64_C(0x1f83d9abfb41bd6b), UINT64_C(0x5be0cd19137e2179)
};
static const uint64_t iv384[8] = {
    UINT64_C(0xcbbb9d5dc1059ed8), UINT64_C(0x629a292a367cd507),
    UINT64_C(0x9159015a3070dd17), UINT64_C(0x152fecd8f70e5939),
    UINT64_C(0x67332667ffc00b31), UINT64_C(0x8eb44a8768581511),
    UINT64_C(0xdb0c2e0d64f98fa7), UINT64_C(0x47b5481dbefa4fa4)
};
static const uint32_t k256[64] = {
    0x428a2f98U,0x71374491U,0xb5c0fbcfU,0xe9b5dba5U,0x3956c25bU,0x59f111f1U,0x923f82a4U,0xab1c5ed5U,
    0xd807aa98U,0x12835b01U,0x243185beU,0x550c7dc3U,0x72be5d74U,0x80deb1feU,0x9bdc06a7U,0xc19bf174U,
    0xe49b69c1U,0xefbe4786U,0x0fc19dc6U,0x240ca1ccU,0x2de92c6fU,0x4a7484aaU,0x5cb0a9dcU,0x76f988daU,
    0x983e5152U,0xa831c66dU,0xb00327c8U,0xbf597fc7U,0xc6e00bf3U,0xd5a79147U,0x06ca6351U,0x14292967U,
    0x27b70a85U,0x2e1b2138U,0x4d2c6dfcU,0x53380d13U,0x650a7354U,0x766a0abbU,0x81c2c92eU,0x92722c85U,
    0xa2bfe8a1U,0xa81a664bU,0xc24b8b70U,0xc76c51a3U,0xd192e819U,0xd6990624U,0xf40e3585U,0x106aa070U,
    0x19a4c116U,0x1e376c08U,0x2748774cU,0x34b0bcb5U,0x391c0cb3U,0x4ed8aa4aU,0x5b9cca4fU,0x682e6ff3U,
    0x748f82eeU,0x78a5636fU,0x84c87814U,0x8cc70208U,0x90befffaU,0xa4506cebU,0xbef9a3f7U,0xc67178f2U
};
static const uint64_t k512[80] = {
    UINT64_C(0x428a2f98d728ae22),UINT64_C(0x7137449123ef65cd),UINT64_C(0xb5c0fbcfec4d3b2f),UINT64_C(0xe9b5dba58189dbbc),
    UINT64_C(0x3956c25bf348b538),UINT64_C(0x59f111f1b605d019),UINT64_C(0x923f82a4af194f9b),UINT64_C(0xab1c5ed5da6d8118),
    UINT64_C(0xd807aa98a3030242),UINT64_C(0x12835b0145706fbe),UINT64_C(0x243185be4ee4b28c),UINT64_C(0x550c7dc3d5ffb4e2),
    UINT64_C(0x72be5d74f27b896f),UINT64_C(0x80deb1fe3b1696b1),UINT64_C(0x9bdc06a725c71235),UINT64_C(0xc19bf174cf692694),
    UINT64_C(0xe49b69c19ef14ad2),UINT64_C(0xefbe4786384f25e3),UINT64_C(0x0fc19dc68b8cd5b5),UINT64_C(0x240ca1cc77ac9c65),
    UINT64_C(0x2de92c6f592b0275),UINT64_C(0x4a7484aa6ea6e483),UINT64_C(0x5cb0a9dcbd41fbd4),UINT64_C(0x76f988da831153b5),
    UINT64_C(0x983e5152ee66dfab),UINT64_C(0xa831c66d2db43210),UINT64_C(0xb00327c898fb213f),UINT64_C(0xbf597fc7beef0ee4),
    UINT64_C(0xc6e00bf33da88fc2),UINT64_C(0xd5a79147930aa725),UINT64_C(0x06ca6351e003826f),UINT64_C(0x142929670a0e6e70),
    UINT64_C(0x27b70a8546d22ffc),UINT64_C(0x2e1b21385c26c926),UINT64_C(0x4d2c6dfc5ac42aed),UINT64_C(0x53380d139d95b3df),
    UINT64_C(0x650a73548baf63de),UINT64_C(0x766a0abb3c77b2a8),UINT64_C(0x81c2c92e47edaee6),UINT64_C(0x92722c851482353b),
    UINT64_C(0xa2bfe8a14cf10364),UINT64_C(0xa81a664bbc423001),UINT64_C(0xc24b8b70d0f89791),UINT64_C(0xc76c51a30654be30),
    UINT64_C(0xd192e819d6ef5218),UINT64_C(0xd69906245565a910),UINT64_C(0xf40e35855771202a),UINT64_C(0x106aa07032bbd1b8),
    UINT64_C(0x19a4c116b8d2d0c8),UINT64_C(0x1e376c085141ab53),UINT64_C(0x2748774cdf8eeb99),UINT64_C(0x34b0bcb5e19b48a8),
    UINT64_C(0x391c0cb3c5c95a63),UINT64_C(0x4ed8aa4ae3418acb),UINT64_C(0x5b9cca4f7763e373),UINT64_C(0x682e6ff3d6b2b8a3),
    UINT64_C(0x748f82ee5defb2fc),UINT64_C(0x78a5636f43172f60),UINT64_C(0x84c87814a1f0ab72),UINT64_C(0x8cc702081a6439ec),
    UINT64_C(0x90befffa23631e28),UINT64_C(0xa4506cebde82bde9),UINT64_C(0xbef9a3f7b2c67915),UINT64_C(0xc67178f2e372532b),
    UINT64_C(0xca273eceea26619c),UINT64_C(0xd186b8c721c0c207),UINT64_C(0xeada7dd6cde0eb1e),UINT64_C(0xf57d4f7fee6ed178),
    UINT64_C(0x06f067aa72176fba),UINT64_C(0x0a637dc5a2c898a6),UINT64_C(0x113f9804bef90dae),UINT64_C(0x1b710b35131c471b),
    UINT64_C(0x28db77f523047d84),UINT64_C(0x32caab7b40c72493),UINT64_C(0x3c9ebe0a15c9bebc),UINT64_C(0x431d67c49c100d4c),
    UINT64_C(0x4cc5d4becb3e42b6),UINT64_C(0x597f299cfc657e2a),UINT64_C(0x5fcb6fab3ad6faec),UINT64_C(0x6c44198c4a475817)
};

void bn_sha2_zero(void *storage, size_t length) {
    volatile unsigned char *p = (volatile unsigned char *)storage;
    /* Preserve byte-sized volatile writes while amortizing loop overhead.
     * No alignment requirement, widened access, or skipped remainder. */
    while (length >= 8) {
        p[0]=0; p[1]=0; p[2]=0; p[3]=0;
        p[4]=0; p[5]=0; p[6]=0; p[7]=0;
        p+=8; length-=8;
    }
    while (length != 0) { *p++ = 0; --length; }
}
static uint32_t r32(uint32_t x, unsigned n) { return (x >> n) | (x << (32U-n)); }
static uint64_t r64(uint64_t x, unsigned n) { return (x >> n) | (x << (64U-n)); }
static uint32_t load32(const uint8_t *p) {
    return ((uint32_t)p[0]<<24) | ((uint32_t)p[1]<<16) | ((uint32_t)p[2]<<8) | p[3];
}
static uint64_t load64(const uint8_t *p) { return ((uint64_t)load32(p)<<32) | load32(p+4); }
static void store32(uint8_t *p, uint32_t x) {
    for (unsigned i=0; i<4; ++i) p[i]=(uint8_t)(x >> (24U-8U*i));
}
static void store64(uint8_t *p, uint64_t x) {
    for (unsigned i=0; i<8; ++i) p[i]=(uint8_t)(x >> (56U-8U*i));
}

void bn_sha256_transform(const uint32_t state[8], const uint32_t block[16], uint32_t out[8]) {
    /* Keeping all sensitive work in one object permits explicit erasure.
     * Compiler register/spill remnants are not guaranteed erased by C. */
    struct { uint32_t w[16], v[8], result[8], t1, t2, s0, s1; } work;
    memcpy(work.w, block, sizeof(work.w));
    memcpy(work.v, state, sizeof(work.v));
    for (unsigned t=0; t<64; ++t) {
        if (t>=16) {
            work.s0=r32(work.w[(t-15U)&15U],7)^r32(work.w[(t-15U)&15U],18)^(work.w[(t-15U)&15U]>>3);
            work.s1=r32(work.w[(t-2U)&15U],17)^r32(work.w[(t-2U)&15U],19)^(work.w[(t-2U)&15U]>>10);
            work.w[t&15U]+=work.s0+work.w[(t-7U)&15U]+work.s1;
        }
        work.t1=work.v[7]+(r32(work.v[4],6)^r32(work.v[4],11)^r32(work.v[4],25))
            +((work.v[4]&work.v[5])^(~work.v[4]&work.v[6]))+k256[t]+work.w[t&15U];
        work.t2=(r32(work.v[0],2)^r32(work.v[0],13)^r32(work.v[0],22))
            +((work.v[0]&work.v[1])^(work.v[0]&work.v[2])^(work.v[1]&work.v[2]));
        work.v[7]=work.v[6];
        work.v[6]=work.v[5];
        work.v[5]=work.v[4];
        work.v[4]=work.v[3];
        work.v[3]=work.v[2];
        work.v[2]=work.v[1];
        work.v[1]=work.v[0];
        work.v[4]+=work.t1;
        work.v[0]=work.t1+work.t2;
    }
    for (unsigned i=0; i<8; ++i) work.result[i]=state[i]+work.v[i];
    memcpy(out,work.result,sizeof(work.result));
    bn_sha2_zero(&work,sizeof(work));
}

void bn_sha512_transform(const uint64_t state[8], const uint64_t block[16], uint64_t out[8]) {
    struct { uint64_t w[16], v[8], result[8], t1, t2, s0, s1; } work;
    memcpy(work.w, block, sizeof(work.w));
    memcpy(work.v, state, sizeof(work.v));
    for (unsigned t=0; t<80; ++t) {
        if (t>=16) {
            work.s0=r64(work.w[(t-15U)&15U],1)^r64(work.w[(t-15U)&15U],8)^(work.w[(t-15U)&15U]>>7);
            work.s1=r64(work.w[(t-2U)&15U],19)^r64(work.w[(t-2U)&15U],61)^(work.w[(t-2U)&15U]>>6);
            work.w[t&15U]+=work.s0+work.w[(t-7U)&15U]+work.s1;
        }
        work.t1=work.v[7]+(r64(work.v[4],14)^r64(work.v[4],18)^r64(work.v[4],41))
            +((work.v[4]&work.v[5])^(~work.v[4]&work.v[6]))+k512[t]+work.w[t&15U];
        work.t2=(r64(work.v[0],28)^r64(work.v[0],34)^r64(work.v[0],39))
            +((work.v[0]&work.v[1])^(work.v[0]&work.v[2])^(work.v[1]&work.v[2]));
        work.v[7]=work.v[6];
        work.v[6]=work.v[5];
        work.v[5]=work.v[4];
        work.v[4]=work.v[3];
        work.v[3]=work.v[2];
        work.v[2]=work.v[1];
        work.v[1]=work.v[0];
        work.v[4]+=work.t1;
        work.v[0]=work.t1+work.t2;
    }
    for (unsigned i=0; i<8; ++i) work.result[i]=state[i]+work.v[i];
    memcpy(out,work.result,sizeof(work.result));
    bn_sha2_zero(&work,sizeof(work));
}

static void block256(bn_sha256_ctx *ctx, const uint8_t *data) {
    uint32_t words[16];
    for (unsigned i=0; i<16; ++i) words[i]=load32(data+4U*i);
    bn_sha256_transform(ctx->state,words,ctx->state);
    bn_sha2_zero(words,sizeof(words));
}
static void block512(bn_sha512_ctx *ctx, const uint8_t *data) {
    uint64_t words[16];
    for (unsigned i=0; i<16; ++i) words[i]=load64(data+8U*i);
    bn_sha512_transform(ctx->state,words,ctx->state);
    bn_sha2_zero(words,sizeof(words));
}

void bn_sha256_init_state(bn_sha256_ctx *ctx, const uint32_t state[8], uint64_t bitcount) {
    if (ctx==NULL) return;
    memmove(ctx->state,state,sizeof(ctx->state));
    ctx->bitcount=bitcount;
    bn_sha2_zero(ctx->buffer,sizeof(ctx->buffer));
}
void bn_sha256_init(bn_sha256_ctx *ctx) { bn_sha256_init_state(ctx,bn_sha256_iv,0); }
void bn_sha512_init(bn_sha512_ctx *ctx) {
    if (ctx==NULL) return;
    bn_sha2_zero(ctx,sizeof(*ctx));
    memcpy(ctx->state,bn_sha512_iv,sizeof(ctx->state));
}

void bn_sha256_update(bn_sha256_ctx *ctx, const uint8_t *data, size_t length) {
    if (length==0) return;
    size_t used=(size_t)((ctx->bitcount>>3)&63U);
    ctx->bitcount+=(uint64_t)length<<3;
    if (used!=0) {
        size_t take=64U-used;
        if (take>length) take=length;
        memcpy(ctx->buffer+used,data,take);
        data+=take; length-=take; used+=take;
        if (used!=64) return;
        block256(ctx,ctx->buffer);
    }
    while (length>=64) { block256(ctx,data); data+=64; length-=64; }
    if (length!=0) memcpy(ctx->buffer,data,length);
}
void bn_sha512_update(bn_sha512_ctx *ctx, const uint8_t *data, size_t length) {
    if (length==0) return;
    size_t used=(size_t)((ctx->bitcount[0]>>3)&127U);
    uint64_t previous=ctx->bitcount[0];
    ctx->bitcount[0]+=(uint64_t)length<<3;
    ctx->bitcount[1]+=((uint64_t)length>>61)+(uint64_t)(ctx->bitcount[0]<previous);
    if (used!=0) {
        size_t take=128U-used;
        if (take>length) take=length;
        memcpy(ctx->buffer+used,data,take);
        data+=take; length-=take; used+=take;
        if (used!=128) return;
        block512(ctx,ctx->buffer);
    }
    while (length>=128) { block512(ctx,data); data+=128; length-=128; }
    if (length!=0) memcpy(ctx->buffer,data,length);
}

void bn_sha256_final(bn_sha256_ctx *ctx, uint8_t digest[32]) {
    if (digest!=NULL) {
        size_t used=(size_t)((ctx->bitcount>>3)&63U);
        ctx->buffer[used++]=0x80;
        if (used>56) {
            memset(ctx->buffer+used,0,64U-used);
            block256(ctx,ctx->buffer);
            used=0;
        }
        memset(ctx->buffer+used,0,56U-used);
        store64(ctx->buffer+56,ctx->bitcount);
        block256(ctx,ctx->buffer);
        for (unsigned i=0; i<8; ++i) store32(digest+4U*i,ctx->state[i]);
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void bn_sha512_final(bn_sha512_ctx *ctx, uint8_t digest[64]) {
    if (digest!=NULL) {
        size_t used=(size_t)((ctx->bitcount[0]>>3)&127U);
        ctx->buffer[used++]=0x80;
        if (used>112) {
            memset(ctx->buffer+used,0,128U-used);
            block512(ctx,ctx->buffer);
            used=0;
        }
        memset(ctx->buffer+used,0,112U-used);
        store64(ctx->buffer+112,ctx->bitcount[1]);
        store64(ctx->buffer+120,ctx->bitcount[0]);
        block512(ctx,ctx->buffer);
        for (unsigned i=0; i<8; ++i) store64(digest+8U*i,ctx->state[i]);
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void bn_sha256_raw(const uint8_t *data, size_t length, uint8_t digest[32]) {
    bn_sha256_ctx ctx;
    bn_sha256_init(&ctx); bn_sha256_update(&ctx,data,length); bn_sha256_final(&ctx,digest);
}
void bn_sha512_raw(const uint8_t *data, size_t length, uint8_t digest[64]) {
    bn_sha512_ctx ctx;
    bn_sha512_init(&ctx); bn_sha512_update(&ctx,data,length); bn_sha512_final(&ctx,digest);
}
void bn_sha384_raw(const uint8_t *data, size_t length, uint8_t digest[48]) {
    bn_sha512_ctx ctx;
    uint8_t full[64];
    bn_sha512_init(&ctx);
    memcpy(ctx.state,iv384,sizeof(ctx.state));
    bn_sha512_update(&ctx,data,length);
    bn_sha512_final(&ctx,full);
    if (digest!=NULL) memcpy(digest,full,48);
    bn_sha2_zero(full,sizeof(full));
}
