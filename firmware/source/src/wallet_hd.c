#include "wallet_hd.h"
#include "bw_descriptor_checksum.h"
#include "wallet_bip39.h"
#include "bip32.h"
#include "bip39.h"
#include "memzero.h"
#include "rand.h"
#include "segwit_addr.h"
#include "fault_handler.h"
#include <string.h>
#include <stdlib.h>
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#include "ecdsa.h"
#if !USE_RFC6979
#error "Signing requires RFC6979 deterministic nonces"
#endif
#endif

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "HD module is restricted to the development build"
#endif
#if USE_BIP32_CACHE || USE_BIP39_CACHE || USE_PRECOMPUTED_CP || USE_BIP32_25519_CURVES
#error "Disable HD caches, precomputed tables and non-Bitcoin curves"
#endif

/* Static private workspace avoids adding a multi-kilobyte caller stack frame.
 * Every operation is synchronous and must be serialized by the Secure caller. */
static struct {
    HDNode account_public;
    HDNode work;
    uint8_t seed[64];
    char mnemonic[BWT_BIP39_MNEMONIC_CAPACITY];
    bool ready,public_only;
} hd;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
static struct {
    HDNode account;
    bwt_psbt_review review;
    uint8_t raw[64],roundtrip[64];
    bignum256 scalar_s;
} signing_work;
static bool credential_mismatch;
bool bwt_hd_sign_credential_mismatch(void) {return credential_mismatch;}
#endif

void bwt_hd_clear(void) {
    memzero(&hd, sizeof(hd));
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    memzero(&signing_work,sizeof signing_work);credential_mismatch=false;
#endif
}

static bool all_zero(const void *p,size_t n) {
    const uint8_t *bytes=p;uint8_t difference=0;
    for(size_t i=0;i<n;++i)difference|=bytes[i];
    return difference==0u;
}
bool bwt_hd_enter_public_mode(void) {
    bool ok=hd.ready && hd.account_public.depth==3u &&
        hd.account_public.child_num==UINT32_C(0x80000000) &&
        hd.account_public.is_public_key_set && hd.account_public.curve &&
        (hd.account_public.public_key[0]==2u || hd.account_public.public_key[0]==3u) &&
        all_zero(hd.account_public.private_key,sizeof hd.account_public.private_key) &&
        all_zero(hd.account_public.private_key_extension,sizeof hd.account_public.private_key_extension);
    memzero(&hd.work,sizeof hd.work);memzero(hd.seed,sizeof hd.seed);
    memzero(hd.mnemonic,sizeof hd.mnemonic);mnemonic_clear();
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    memzero(&signing_work,sizeof signing_work);
#endif
    if(!ok){bwt_hd_clear();return false;}
    hd.public_only=true;
    return true;
}

void random_buffer(uint8_t *out, size_t length) {
    if (!bwt_hd_platform_random(out, length)) {
        if (out != NULL) memzero(out, length);
        bwt_hd_clear();
        tc_fault_handler("HD random source failed");
        abort();
    }
}

static bool descriptor_build(char *out, size_t capacity, const char *fp,
                             const char *tpub, unsigned branch) {
    const char *parts[] = {"wpkh([", fp, "/84h/0h/0h]", tpub,
                           branch == 0u ? "/0/*)" : "/1/*)"};
    size_t used = 0;
    for (size_t i = 0; i < sizeof(parts)/sizeof(parts[0]); ++i) {
        size_t n = strlen(parts[i]);
        if (used >= capacity || n >= capacity - used) return false;
        memcpy(out + used, parts[i], n);
        used += n;
    }
    out[used] = 0;
    return descriptor_finish(out, capacity);
}

bool bwt_hd_passphrase_valid(const char *passphrase,size_t passphrase_len) {
    if(!passphrase || passphrase_len>BWT_HD_PASSPHRASE_MAX)return false;
    for(size_t i=0;i<passphrase_len;++i) {
        unsigned char ch=(unsigned char)passphrase[i];
        if(ch<0x20u || ch>0x7eu)return false;
    }
    return true;
}
static bool derive_seed(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len) {
    bool ok=false;
    char terminated[BWT_HD_PASSPHRASE_MAX+1u]={0};
    if(!bwt_hd_passphrase_valid(passphrase,passphrase_len) ||
       !bwt_bip39_from_entropy(entropy,entropy_len,hd.mnemonic,sizeof hd.mnemonic))goto done;
    memcpy(terminated,passphrase,passphrase_len);
    /* English mnemonic and printable ASCII are already NFKD. The bounded
     * terminated copy prevents the vendor's256-byte truncation behavior. */
    mnemonic_to_seed(hd.mnemonic,terminated,hd.seed,NULL);
    ok=true;
done:
    memzero(terminated,sizeof terminated);
    return ok;
}
bool bwt_hd_open_entropy(const uint8_t *entropy,size_t entropy_len,
    bwt_hd_public *out) {
    return bwt_hd_open_entropy_passphrase(entropy,entropy_len,"",0,out);
}
bool bwt_hd_open_entropy_passphrase(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,bwt_hd_public *out) {
    bool ok = false;
    bwt_hd_clear();
    if (out == NULL) return false;
    memzero(out, sizeof(*out));
    if (entropy == NULL || entropy_len != 32u) return false;
    if (!derive_seed(entropy,entropy_len,passphrase,passphrase_len)) goto done;
    if (!hdnode_from_seed(hd.seed, sizeof(hd.seed), "secp256k1", &hd.work)) goto done;
    if (hdnode_fill_public_key(&hd.work) != 0) goto done;
    uint32_t fingerprint = hdnode_fingerprint(&hd.work);
    static const char hex[] = "0123456789abcdef";
    for (unsigned i = 0; i < 8; ++i)
        out->master_fingerprint[i] = hex[(fingerprint >> (28u - 4u*i)) & 15u];
    if (!hdnode_private_ckd_prime(&hd.work, 84u) ||
        !hdnode_private_ckd_prime(&hd.work, 0u)) goto done;
    if (hdnode_fill_public_key(&hd.work) != 0) goto done;
    uint32_t parent = hdnode_fingerprint(&hd.work);
    if (!hdnode_private_ckd_prime(&hd.work, 0u) || hdnode_fill_public_key(&hd.work) != 0) goto done;
    if (!hdnode_serialize_public(&hd.work, parent, UINT32_C(0x0488b21e),
                                 out->account_tpub, sizeof(out->account_tpub))) goto done;
    if (!hdnode_from_xpub(hd.work.depth, hd.work.child_num, hd.work.chain_code,
                           hd.work.public_key, "secp256k1", &hd.account_public)) goto done;
    if (!descriptor_build(out->receive_descriptor, sizeof(out->receive_descriptor),
                          out->master_fingerprint, out->account_tpub, 0)) goto done;
    if (!descriptor_build(out->change_descriptor, sizeof(out->change_descriptor),
                          out->master_fingerprint, out->account_tpub, 1)) goto done;
    hd.ready = ok = true;
done:
    memzero(&hd.work, sizeof(hd.work));
    memzero(hd.seed, sizeof(hd.seed));
    memzero(hd.mnemonic, sizeof(hd.mnemonic));
    if (!ok) { bwt_hd_clear(); memzero(out, sizeof(*out)); }
    return ok;
}

bool bwt_hd_address(unsigned branch, uint32_t index, char *out, size_t capacity) {
    bool ok = false;
    uint8_t hash[32] = {0};
    char address[BWT_HD_ADDRESS_CAPACITY] = {0};
    if (out != NULL) memzero(out, capacity);
    if (!hd.ready || out == NULL || capacity == 0u || branch > 1u || index > BWT_HD_MAX_INDEX) goto done;
    hd.work = hd.account_public;
    if (!hdnode_public_ckd(&hd.work, branch) || !hdnode_public_ckd(&hd.work, index)) goto done;
    ecdsa_get_pubkeyhash(hd.work.public_key, HASHER_SHA2_RIPEMD, hash);
    if (!segwit_addr_encode(address, "bc", 0, hash, 20u)) goto done;
    size_t length = strlen(address);
    if (length >= capacity) goto done;
    memcpy(out, address, length + 1u);
    ok = true;
done:
    memzero(&hd.work, sizeof(hd.work));
    memzero(hash, sizeof(hash));
    memzero(address, sizeof(address));
    return ok;
}

#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
bool bwt_hd_sign_review(const uint8_t *entropy,size_t entropy_len,
    const uint8_t review_id[32],bwt_hd_signatures *out) {
    return bwt_hd_sign_review_passphrase(entropy,entropy_len,"",0,review_id,out);
}
#endif
static bool sign_review_internal(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,
    const uint8_t review_id[32],bwt_hd_signatures *out,
    bwt_hd_authorization_gate gate,void *ctx) {
    bool ok=false;credential_mismatch=false;
    memzero(&signing_work,sizeof signing_work);
    if(out)memzero(out,sizeof *out);
    if(!out || !entropy || entropy_len!=32u || !review_id)goto done;
#if defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
    if(!gate || !hd.public_only || !hd.ready || !gate(ctx))goto done;
#else
    if(gate) {
        if(!hd.public_only || !hd.ready || !gate(ctx))goto done;
    } else if(hd.public_only)goto done;
#endif
    if(!bwt_psbt_review_get(&signing_work.review) ||
       memcmp(review_id,signing_work.review.review_id,32) ||
       !signing_work.review.input_count ||
       signing_work.review.input_count>BWT_PSBT_MAX_INPUTS)goto done;
    if(!derive_seed(entropy,entropy_len,passphrase,passphrase_len))goto done;
    if(gate && !gate(ctx))goto done; /* Fresh check after the BIP39 KDF. */
    if(!hdnode_from_seed(hd.seed,sizeof hd.seed,"secp256k1",&signing_work.account) ||
       !hdnode_private_ckd_prime(&signing_work.account,84u) ||
       !hdnode_private_ckd_prime(&signing_work.account,0u) ||
       !hdnode_private_ckd_prime(&signing_work.account,0u))goto done;
    if(gate && hdnode_fill_public_key(&signing_work.account)!=0)goto done;
    if(gate && (signing_work.account.depth!=hd.account_public.depth ||
       signing_work.account.child_num!=hd.account_public.child_num ||
       memcmp(signing_work.account.chain_code,hd.account_public.chain_code,32) ||
       memcmp(signing_work.account.public_key,hd.account_public.public_key,33))) {
        credential_mismatch=true;goto done;
    }
    for(unsigned i=0;i<signing_work.review.input_count;++i) {
        const bwt_psbt_input_review *input=&signing_work.review.inputs[i];
        if(input->branch>1u || input->index>BWT_HD_MAX_INDEX)goto done;
        hd.work=signing_work.account;
        if(!hdnode_private_ckd(&hd.work,input->branch) ||
           !hdnode_private_ckd(&hd.work,input->index) ||
           hdnode_fill_public_key(&hd.work)!=0 ||
           memcmp(hd.work.public_key,input->pubkey,33))goto done;
        if(gate && !gate(ctx))goto done; /* After private CKD, directly before ECDSA. */
        if(ecdsa_sign_digest(hd.work.curve->params,hd.work.private_key,
            input->sighash_all,signing_work.raw,NULL,NULL)!=0)goto done;
        /* A separate ECDSA verification path checks the signature before DER
         * conversion; the backend normalizes S to <= curve order/2. */
        if(ecdsa_verify_digest(hd.work.curve->params,input->pubkey,
            signing_work.raw,input->sighash_all)!=0)goto done;
        bn_read_be(signing_work.raw+32,&signing_work.scalar_s);
        if(bn_is_zero(&signing_work.scalar_s) ||
           bn_is_less(&hd.work.curve->params->order_half,&signing_work.scalar_s))goto done;
        int n=ecdsa_sig_to_der(signing_work.raw,out->der[i]);
        if(n<8 || n>71 ||
           ecdsa_sig_from_der(out->der[i],(size_t)n,signing_work.roundtrip)!=0 ||
           memcmp(signing_work.raw,signing_work.roundtrip,64))goto done;
        out->length[i]=(uint8_t)n;
        memzero(&hd.work,sizeof hd.work);
        memzero(signing_work.raw,sizeof signing_work.raw);
        memzero(signing_work.roundtrip,sizeof signing_work.roundtrip);
    }
    out->count=signing_work.review.input_count;ok=true;
done:
    memzero(&hd.work,sizeof hd.work);
    memzero(hd.seed,sizeof hd.seed);
    memzero(hd.mnemonic,sizeof hd.mnemonic);
    memzero(&signing_work,sizeof signing_work);
    if(!ok && out)memzero(out,sizeof *out);
    return ok;
}
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
bool bwt_hd_sign_review_passphrase(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,
    const uint8_t review_id[32],bwt_hd_signatures *out) {
    return sign_review_internal(entropy,entropy_len,passphrase,passphrase_len,
        review_id,out,NULL,NULL);
}
#endif
bool bwt_hd_sign_review_authorized(const uint8_t *entropy,size_t entropy_len,
    const char *passphrase,size_t passphrase_len,const uint8_t review_id[32],
    bwt_hd_signatures *out,bwt_hd_authorization_gate gate,void *ctx) {
    if(!gate) {
        credential_mismatch=false;
        if(out)memzero(out,sizeof *out);
        memzero(&hd.work,sizeof hd.work);memzero(hd.seed,sizeof hd.seed);
        memzero(hd.mnemonic,sizeof hd.mnemonic);memzero(&signing_work,sizeof signing_work);
        return false;
    }
    return sign_review_internal(entropy,entropy_len,passphrase,passphrase_len,
        review_id,out,gate,ctx);
}
#endif
