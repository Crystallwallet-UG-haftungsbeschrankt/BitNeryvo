/* Experimental ABI adapter for unchanged Bitcoin consumers of sha2.h.
 * No vendor implementation is included. Contexts are copied field by field;
 * distinct structure types are never accessed through incompatible pointers.
 */
#include "bn_sha2.h"
#include "sha2.h"
#include <string.h>

/* Public ABI constants, FIPS 180-4 section 5.3. */
const uint32_t sha256_initial_hash_value[8] = {
    0x6a09e667U,0xbb67ae85U,0x3c6ef372U,0xa54ff53aU,
    0x510e527fU,0x9b05688cU,0x1f83d9abU,0x5be0cd19U
};
const uint64_t sha512_initial_hash_value[8] = {
    UINT64_C(0x6a09e667f3bcc908),UINT64_C(0xbb67ae8584caa73b),
    UINT64_C(0x3c6ef372fe94f82b),UINT64_C(0xa54ff53a5f1d36f1),
    UINT64_C(0x510e527fade682d1),UINT64_C(0x9b05688c2b3e6c1f),
    UINT64_C(0x1f83d9abfb41bd6b),UINT64_C(0x5be0cd19137e2179)
};

static void import256(bn_sha256_ctx *to, const SHA256_CTX *from) {
    memcpy(to->state,from->state,sizeof(to->state));
    to->bitcount=from->bitcount;
    /* Only the partial block has meaning. PBKDF2 may initialize the state
     * and bitcount directly with no initialized bytes in buffer. */
    memset(to->buffer,0,sizeof(to->buffer));
    memcpy(to->buffer,from->buffer,(size_t)((from->bitcount>>3)&63U));
}
static void export256(SHA256_CTX *to, const bn_sha256_ctx *from) {
    memcpy(to->state,from->state,sizeof(to->state));
    to->bitcount=from->bitcount;
    memcpy(to->buffer,from->buffer,sizeof(to->buffer));
}
static void import512(bn_sha512_ctx *to, const SHA512_CTX *from) {
    memcpy(to->state,from->state,sizeof(to->state));
    memcpy(to->bitcount,from->bitcount,sizeof(to->bitcount));
    memset(to->buffer,0,sizeof(to->buffer));
    memcpy(to->buffer,from->buffer,(size_t)((from->bitcount[0]>>3)&127U));
}
static void export512(SHA512_CTX *to, const bn_sha512_ctx *from) {
    memcpy(to->state,from->state,sizeof(to->state));
    memcpy(to->bitcount,from->bitcount,sizeof(to->bitcount));
    memcpy(to->buffer,from->buffer,sizeof(to->buffer));
}

void sha256_Transform(const uint32_t *state, const uint32_t *data, uint32_t *out) {
    bn_sha256_transform(state,data,out);
}
void sha512_Transform(const uint64_t *state, const uint64_t *data, uint64_t *out) {
    bn_sha512_transform(state,data,out);
}
void sha256_Init_ex(SHA256_CTX *ctx, const uint32_t state[8], uint64_t bits) {
    if (ctx==NULL) return;
    bn_sha256_ctx own;
    bn_sha256_init_state(&own,state,bits);
    export256(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void sha256_Init(SHA256_CTX *ctx) { sha256_Init_ex(ctx,bn_sha256_iv,0); }
void sha512_Init(SHA512_CTX *ctx) {
    if (ctx==NULL) return;
    bn_sha512_ctx own;
    bn_sha512_init(&own);
    export512(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void sha256_Update(SHA256_CTX *ctx, const uint8_t *data, size_t length) {
    if (length==0) return;
    bn_sha256_ctx own;
    import256(&own,ctx);
    bn_sha256_update(&own,data,length);
    export256(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void sha512_Update(SHA512_CTX *ctx, const uint8_t *data, size_t length) {
    if (length==0) return;
    bn_sha512_ctx own;
    import512(&own,ctx);
    bn_sha512_update(&own,data,length);
    export512(ctx,&own);
    bn_sha2_zero(&own,sizeof(own));
}
void sha256_Final(SHA256_CTX *ctx, uint8_t digest[32]) {
    if (digest!=NULL) {
        bn_sha256_ctx own;
        import256(&own,ctx);
        bn_sha256_final(&own,digest);
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
}
void sha512_Final(SHA512_CTX *ctx, uint8_t digest[64]) {
    if (digest!=NULL) {
        bn_sha512_ctx own;
        import512(&own,ctx);
        bn_sha512_final(&own,digest);
    }
    bn_sha2_zero(ctx,sizeof(*ctx));
}

static char *hex_digest(const uint8_t *digest, size_t length, char *output) {
    static const char hex[]="0123456789abcdef";
    for (size_t i=0; i<length; ++i) {
        *output++=hex[digest[i]>>4];
        *output++=hex[digest[i]&15U];
    }
    *output='\0';
    return output; /* Existing End/Data ABI returns the terminating NUL. */
}
char *sha256_End(SHA256_CTX *ctx, char output[65]) {
    if (output==NULL) { sha256_Final(ctx,NULL); return NULL; }
    uint8_t digest[32];
    sha256_Final(ctx,digest);
    char *end=hex_digest(digest,sizeof(digest),output);
    bn_sha2_zero(digest,sizeof(digest));
    return end;
}
char *sha512_End(SHA512_CTX *ctx, char output[129]) {
    if (output==NULL) { sha512_Final(ctx,NULL); return NULL; }
    uint8_t digest[64];
    sha512_Final(ctx,digest);
    char *end=hex_digest(digest,sizeof(digest),output);
    bn_sha2_zero(digest,sizeof(digest));
    return end;
}
void sha256_Raw(const uint8_t *data, size_t length, uint8_t digest[32]) { bn_sha256_raw(data,length,digest); }
void sha512_Raw(const uint8_t *data, size_t length, uint8_t digest[64]) { bn_sha512_raw(data,length,digest); }
void sha384_Raw(const uint8_t *data, size_t length, uint8_t digest[48]) { bn_sha384_raw(data,length,digest); }
char *sha256_Data(const uint8_t *data, size_t length, char output[65]) {
    SHA256_CTX ctx;
    sha256_Init(&ctx); sha256_Update(&ctx,data,length); return sha256_End(&ctx,output);
}
char *sha512_Data(const uint8_t *data, size_t length, char output[129]) {
    SHA512_CTX ctx;
    sha512_Init(&ctx); sha512_Update(&ctx,data,length); return sha512_End(&ctx,output);
}
