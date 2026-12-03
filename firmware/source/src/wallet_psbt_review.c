#include "wallet_psbt_review.h"
#include "bip32.h"
#include "hasher.h"
#include "memzero.h"
#include "segwit_addr.h"
#include "sha2.h"
#include <string.h>

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "PSBT review is restricted to the MAINNET development build"
#endif
#if USE_BIP32_CACHE || USE_BIP39_CACHE || USE_PRECOMPUTED_CP || USE_BIP32_25519_CURVES
#error "PSBT review requires the existing bounded Bitcoin backend configuration"
#endif

#define MONEY_MAX UINT64_C(2100000000000000)
#define PREV_MAX_INPUTS 128u
#define PREV_MAX_OUTPUTS 128u
#define PREV_MAX_STACK_ITEMS 128u
typedef struct { const uint8_t *p; size_t n; } span;
typedef struct { const uint8_t *p,*end; } cursor;
typedef struct {
    span previous,witness,origin;
    const uint8_t *pubkey,*outpoint,*sequence;
} input_map;
typedef struct { span origin; const uint8_t *pubkey; } output_map;
/* Only the RAM product places this raw, public input copy in the existing
 * Secure UI SRAM. The linker bounds it separately from framebuffer/transport;
 * early runtime reset and every review clear scrub it explicitly. Metadata,
 * trust decisions and account state retain their ordinary BSS lifecycle. */
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
#define BWT_PSBT_INPUT_STORAGE __attribute__((section(".bw_secure_psbt_input"),aligned(32)))
#else
#define BWT_PSBT_INPUT_STORAGE
#endif
static uint8_t psbt_bytes[BWT_PSBT_MAX_BYTES] BWT_PSBT_INPUT_STORAGE;
static struct {
    size_t length;
    bwt_psbt_review review;
    input_map inputs[BWT_PSBT_MAX_INPUTS];
    output_map outputs[BWT_PSBT_MAX_OUTPUTS];
    HDNode account;
    uint32_t account_parent_fingerprint;
    uint8_t fingerprint[4];
    span transaction,serialized_outputs;
    const uint8_t *version,*locktime;
    bool ready;
} state;

void bwt_psbt_review_clear(void) {
    memzero(&state,sizeof state);
    memzero(psbt_bytes,sizeof psbt_bytes);
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|(uint32_t)p[3];
}
static uint64_t le64(const uint8_t *p) { return le32(p)|((uint64_t)le32(p+4)<<32); }
static void put64(uint8_t *p,uint64_t value) {
    for(unsigned i=0;i<8;++i) {p[i]=(uint8_t)value;value>>=8;}
}
static bool take(cursor *c,size_t n,span *out) {
    if(n>(size_t)(c->end-c->p))return false;
    if(out){out->p=c->p;out->n=n;}
    c->p+=n;return true;
}
static bool compact(cursor *c,uint64_t *out) {
    span s;
    if(!take(c,1,&s))return false;
    uint8_t tag=s.p[0];
    if(tag<253){*out=tag;return true;}
    size_t n=tag==253?2u:tag==254?4u:8u;
    if(!take(c,n,&s))return false;
    uint64_t v=n==2?((uint64_t)s.p[0]|(uint64_t)s.p[1]<<8):n==4?le32(s.p):le64(s.p);
    if((n==2 && v<253u)||(n==4 && v<=65535u)||(n==8 && v<=UINT32_MAX))return false;
    *out=v;return true;
}
static bool sized(cursor *c,span *out) {
    uint64_t n;
    return compact(c,&n) && n<=(uint64_t)(c->end-c->p) && take(c,(size_t)n,out);
}
static void hash256_end(SHA256_CTX *ctx,uint8_t out[32]) {
    uint8_t first[32];sha256_Final(ctx,first);sha256_Raw(first,sizeof first,out);
    memzero(first,sizeof first);memzero(ctx,sizeof *ctx);
}
static bool money_add(uint64_t *sum,uint64_t value) {
    if(value>MONEY_MAX || *sum>MONEY_MAX-value)return false;
    *sum+=value;return true;
}
static bool p2wpkh(span script) {
    return script.n==22 && script.p[0]==0 && script.p[1]==20;
}
static void hash160(const uint8_t pubkey[33],uint8_t out[20]) {
    /* Upstream Hasher writes its SHA256 intermediate (32 bytes) even for
     * HASH160; never point it directly into a 20-byte script payload. */
    uint8_t hash[HASHER_DIGEST_LENGTH];
    hasher_Raw(HASHER_SHA2_RIPEMD,pubkey,33,hash);
    memcpy(out,hash,20);memzero(hash,sizeof hash);
}

/* Whitelist-only PSBTv0 maps. Every supported type has at most one entry;
 * a second BIP32 key (even a different key) is outside this singlesig profile. */
static bwt_psbt_result map(cursor *c,unsigned kind,unsigned index) {
    uint32_t seen=0;
    for(;;) {
        uint64_t key_length,type;
        span key,value;
        if(!compact(c,&key_length))return BWT_PSBT_ENCODING;
        if(!key_length)break;
        if(key_length>(uint64_t)(c->end-c->p))return BWT_PSBT_ENCODING;
        if(!take(c,(size_t)key_length,&key) || !sized(c,&value))return BWT_PSBT_ENCODING;
        cursor k={key.p,key.p+key.n};
        if(!compact(&k,&type))return BWT_PSBT_ENCODING;
        unsigned bit;
        bool derivation=false;
        if(kind==0) {
            if(type!=0 && type!=1 && type!=0xfb)return BWT_PSBT_UNSUPPORTED;
            bit=type==0?1u:type==1?4u:2u;
        } else if(kind==1) {
            if(type!=0 && type!=1 && type!=3 && type!=6)return BWT_PSBT_UNSUPPORTED;
            bit=1u<<(unsigned)type;derivation=type==6;
        } else {
            if(type!=2)return BWT_PSBT_UNSUPPORTED;
            bit=1u;derivation=true;
        }
        if(seen&bit) {
            const uint8_t *prior=kind==1?state.inputs[index].pubkey:
                kind==2?state.outputs[index].pubkey:NULL;
            if(derivation && prior && k.end-k.p==33 && memcmp(prior,k.p,33))
                return BWT_PSBT_UNSUPPORTED;
            return BWT_PSBT_DUPLICATE;
        }
        seen|=bit;
        if(kind==0 && type==1) {
            /* Optional Sparrow/BIP174 metadata, NEVER a source of authority.
             * Match all 78 serialized xpub bytes and its complete origin to
             * the already trusted local account. At most one global xpub. */
            if(k.end-k.p!=78 || value.n!=16 ||
               be32(k.p)!=UINT32_C(0x0488b21e) || k.p[4]!=3 ||
               be32(k.p+5)!=state.account_parent_fingerprint ||
               be32(k.p+9)!=UINT32_C(0x80000000) ||
               memcmp(k.p+13,state.account.chain_code,32) ||
               memcmp(k.p+45,state.account.public_key,33) ||
               memcmp(value.p,state.fingerprint,4) ||
               le32(value.p+4)!=UINT32_C(0x80000054) ||
               le32(value.p+8)!=UINT32_C(0x80000000) ||
               le32(value.p+12)!=UINT32_C(0x80000000))return BWT_PSBT_ACCOUNT;
        } else if(derivation) {
            if(k.end-k.p!=33 || (k.p[0]!=2 && k.p[0]!=3) || value.n!=24)
                return BWT_PSBT_ORIGIN;
            if(kind==1){state.inputs[index].pubkey=k.p;state.inputs[index].origin=value;}
            else {state.outputs[index].pubkey=k.p;state.outputs[index].origin=value;}
        } else {
            if(k.p!=k.end)return BWT_PSBT_ENCODING;
            if(kind==0) {
                if(type==0)state.transaction=value;
                else if(value.n!=4 || le32(value.p)!=0)return BWT_PSBT_UNSUPPORTED;
            } else if(type==0)state.inputs[index].previous=value;
            else if(type==1)state.inputs[index].witness=value;
            else if(value.n!=4 || le32(value.p)!=1)return BWT_PSBT_UNSUPPORTED;
        }
    }
    if(kind==0 && !(seen&1u))return BWT_PSBT_ENCODING;
    if(kind==1 && !(seen&1u))return BWT_PSBT_UTXO_REQUIRED;
    if(kind==1 && !(seen&(1u<<6)))return BWT_PSBT_ORIGIN;
    return BWT_PSBT_OK;
}

static bwt_psbt_result unsigned_transaction(void) {
    cursor c={state.transaction.p,state.transaction.p+state.transaction.n};
    span s,script;
    uint64_t n;
    if(!take(&c,4,&s))return BWT_PSBT_ENCODING;
    state.version=s.p;state.review.tx_version=le32(s.p);
    if(state.review.tx_version!=1 && state.review.tx_version!=2)return BWT_PSBT_UNSUPPORTED;
    if(!compact(&c,&n))return BWT_PSBT_ENCODING;
    if(!n || n>BWT_PSBT_MAX_INPUTS)return BWT_PSBT_LIMIT;
    state.review.input_count=(uint8_t)n;
    for(unsigned i=0;i<state.review.input_count;++i) {
        bwt_psbt_input_review *r=&state.review.inputs[i];
        if(!take(&c,36,&s))return BWT_PSBT_ENCODING;
        state.inputs[i].outpoint=s.p;r->prev_index=le32(s.p+32);
        if(r->prev_index==UINT32_MAX)return BWT_PSBT_UNSUPPORTED; /* No coinbase spend. */
        for(unsigned j=0;j<32;++j)r->prev_txid[j]=s.p[31-j];
        for(unsigned j=0;j<i;++j)
            if(!memcmp(state.inputs[j].outpoint,s.p,36))return BWT_PSBT_DUPLICATE;
        if(!sized(&c,&script))return BWT_PSBT_ENCODING;
        if(script.n)return BWT_PSBT_UNSUPPORTED;
        if(!take(&c,4,&s))return BWT_PSBT_ENCODING;
        state.inputs[i].sequence=s.p;r->sequence=le32(s.p);
        /* No relative timelock semantics in this first review profile. */
        if(r->sequence<UINT32_C(0xfffffffd))return BWT_PSBT_UNSUPPORTED;
        if(r->sequence<UINT32_C(0xfffffffe))state.review.replaceable=true;
    }
    if(!compact(&c,&n))return BWT_PSBT_ENCODING;
    if(!n || n>BWT_PSBT_MAX_OUTPUTS)return BWT_PSBT_LIMIT;
    state.review.output_count=(uint8_t)n;
    state.serialized_outputs.p=c.p;
    for(unsigned i=0;i<state.review.output_count;++i) {
        bwt_psbt_output_review *r=&state.review.outputs[i];
        if(!take(&c,8,&s) || !sized(&c,&script))return BWT_PSBT_ENCODING;
        r->value_sat=le64(s.p);
        if(!money_add(&state.review.output_sat,r->value_sat))return BWT_PSBT_AMOUNT;
        if(!p2wpkh(script))return BWT_PSBT_UNSUPPORTED;
        memcpy(r->script,script.p,22);r->branch=r->index=UINT32_MAX;
        if(!segwit_addr_encode(r->address,"bc",0,script.p+2,20))return BWT_PSBT_ENCODING;
    }
    state.serialized_outputs.n=(size_t)(c.p-state.serialized_outputs.p);
    if(!take(&c,4,&s) || c.p!=c.end)return BWT_PSBT_ENCODING;
    state.locktime=s.p;state.review.locktime=le32(s.p);
    state.review.unsigned_bytes=(uint32_t)state.transaction.n;
    return BWT_PSBT_OK;
}

/* Parse a full previous transaction, including optional witness, while hashing
 * only its original non-witness serialization. Bounded loops and no allocations.
 * This validates the txid commitment, not Bitcoin consensus or chain inclusion. */
static bwt_psbt_result previous_output(span raw,uint32_t selected,
    const uint8_t expected_txid[32],uint64_t *amount,span *script) {
    cursor c={raw.p,raw.p+raw.n};span version,s,selected_script={0};
    uint64_t count,outputs,items,total=0;bool witness=false,has_witness=false;
    if(!take(&c,4,&version))return BWT_PSBT_ENCODING;
    if(le32(version.p)!=1 && le32(version.p)!=2)return BWT_PSBT_UNSUPPORTED;
    if(c.p==c.end)return BWT_PSBT_ENCODING;
    if(*c.p==0) {
        if(!take(&c,2,&s) || s.p[1]!=1)return BWT_PSBT_ENCODING;
        witness=true;
    }
    const uint8_t *stripped_begin=c.p;
    if(!compact(&c,&count))return BWT_PSBT_ENCODING;
    if(!count || count>PREV_MAX_INPUTS)return BWT_PSBT_LIMIT;
    for(uint64_t i=0;i<count;++i) {
        if(!take(&c,36,NULL) || !sized(&c,&s) || !take(&c,4,NULL))return BWT_PSBT_ENCODING;
        if(s.n>10000u)return BWT_PSBT_LIMIT;
    }
    if(!compact(&c,&outputs))return BWT_PSBT_ENCODING;
    if(!outputs || outputs>PREV_MAX_OUTPUTS)return BWT_PSBT_LIMIT;
    if(selected>=outputs)return BWT_PSBT_UTXO_MISMATCH;
    for(uint64_t i=0;i<outputs;++i) {
        span v;
        if(!take(&c,8,&v) || !sized(&c,&s))return BWT_PSBT_ENCODING;
        if(s.n>10000u)return BWT_PSBT_LIMIT;
        uint64_t value=le64(v.p);
        if(!money_add(&total,value))return BWT_PSBT_AMOUNT;
        if(i==selected){*amount=value;selected_script=s;}
    }
    const uint8_t *stripped_end=c.p;
    if(witness) {
        for(uint64_t i=0;i<count;++i) {
            if(!compact(&c,&items))return BWT_PSBT_ENCODING;
            if(items>PREV_MAX_STACK_ITEMS)return BWT_PSBT_LIMIT;
            if(items)has_witness=true;
            for(uint64_t j=0;j<items;++j)if(!sized(&c,&s))return BWT_PSBT_ENCODING;
        }
        if(!has_witness)return BWT_PSBT_ENCODING;
    }
    if(!take(&c,4,&s) || c.p!=c.end)return BWT_PSBT_ENCODING;
    SHA256_CTX hash;uint8_t txid[32];
    sha256_Init(&hash);sha256_Update(&hash,version.p,4);
    sha256_Update(&hash,stripped_begin,(size_t)(stripped_end-stripped_begin));
    sha256_Update(&hash,s.p,4);hash256_end(&hash,txid);
    bool matches=memcmp(txid,expected_txid,32)==0;memzero(txid,sizeof txid);
    if(!matches)return BWT_PSBT_UTXO_MISMATCH;
    *script=selected_script;return BWT_PSBT_OK;
}

static bwt_psbt_result derive_origin(span origin,const uint8_t *pubkey,
    uint32_t *branch,uint32_t *index,uint8_t script[22]) {
    if(origin.n!=24 || !pubkey || memcmp(origin.p,state.fingerprint,4) ||
       le32(origin.p+4)!=UINT32_C(0x80000054) ||
       le32(origin.p+8)!=UINT32_C(0x80000000) ||
       le32(origin.p+12)!=UINT32_C(0x80000000))return BWT_PSBT_ORIGIN;
    *branch=le32(origin.p+16);*index=le32(origin.p+20);
    if(*branch>1 || *index>BWT_PSBT_MAX_INDEX)return BWT_PSBT_ORIGIN;
    HDNode child=state.account;
    bool ok=hdnode_public_ckd(&child,*branch) && hdnode_public_ckd(&child,*index) &&
            !memcmp(child.public_key,pubkey,33);
    if(ok) {
        script[0]=0;script[1]=20;
        hash160(child.public_key,script+2);
    }
    memzero(&child,sizeof child);
    return ok?BWT_PSBT_OK:BWT_PSBT_ORIGIN;
}
static bwt_psbt_result verify_inputs_outputs(void) {
    for(unsigned i=0;i<state.review.input_count;++i) {
        input_map *m=&state.inputs[i];bwt_psbt_input_review *r=&state.review.inputs[i];
        uint8_t own_script[22];span script={0};
        bwt_psbt_result error=derive_origin(m->origin,m->pubkey,&r->branch,&r->index,own_script);
        if(error!=BWT_PSBT_OK)return error;
        error=previous_output(m->previous,r->prev_index,m->outpoint,&r->value_sat,&script);
        if(error!=BWT_PSBT_OK)return error;
        if(!p2wpkh(script) || memcmp(script.p,own_script,22))return BWT_PSBT_UTXO_MISMATCH;
        if(m->witness.p) {
            cursor c={m->witness.p,m->witness.p+m->witness.n};span value,witness_script;
            if(!take(&c,8,&value) || !sized(&c,&witness_script) || c.p!=c.end)
                return BWT_PSBT_ENCODING;
            if(le64(value.p)!=r->value_sat || !p2wpkh(witness_script) ||
               memcmp(witness_script.p,own_script,22))return BWT_PSBT_UTXO_MISMATCH;
        }
        if(!money_add(&state.review.input_sat,r->value_sat))return BWT_PSBT_AMOUNT;
        memcpy(r->pubkey,m->pubkey,33);
    }
    for(unsigned i=0;i<state.review.output_count;++i) {
        output_map *m=&state.outputs[i];bwt_psbt_output_review *r=&state.review.outputs[i];
        if(m->origin.p) {
            uint8_t own_script[22];
            bwt_psbt_result error=derive_origin(m->origin,m->pubkey,&r->branch,&r->index,own_script);
            if(error!=BWT_PSBT_OK)return error;
            if(memcmp(r->script,own_script,22))return BWT_PSBT_ORIGIN;
            r->kind=r->branch==1?BWT_PSBT_CHANGE:BWT_PSBT_OWN_RECEIVE;
        }
        if(r->kind==BWT_PSBT_CHANGE)state.review.change_sat+=r->value_sat;
        else state.review.recipient_sat+=r->value_sat;
    }
    if(state.review.output_sat>state.review.input_sat)return BWT_PSBT_AMOUNT;
    state.review.fee_sat=state.review.input_sat-state.review.output_sat;
    /* Unsigned legacy-size bytes are a strict LOWER bound on signed P2WPKH
     * vbytes. This deliberately conservative cap never understates feerate. */
    uint64_t rate=(state.review.fee_sat+state.review.unsigned_bytes-1u)/state.review.unsigned_bytes;
    if(state.review.fee_sat>BWT_PSBT_MAX_FEE_SAT ||
       state.review.fee_sat*20u>state.review.input_sat || rate>BWT_PSBT_MAX_RATE_SAT_VBYTE)
        return BWT_PSBT_FEE_POLICY;
    state.review.fee_rate_upper_sat_vbyte=(uint32_t)rate;
    return BWT_PSBT_OK;
}

static void sighashes(void) {
    SHA256_CTX ctx;uint8_t prevouts[32],sequences[32],outputs[32],amount[8];
    sha256_Init(&ctx);
    for(unsigned i=0;i<state.review.input_count;++i)sha256_Update(&ctx,state.inputs[i].outpoint,36);
    hash256_end(&ctx,prevouts);sha256_Init(&ctx);
    for(unsigned i=0;i<state.review.input_count;++i)sha256_Update(&ctx,state.inputs[i].sequence,4);
    hash256_end(&ctx,sequences);sha256_Init(&ctx);
    sha256_Update(&ctx,state.serialized_outputs.p,state.serialized_outputs.n);
    hash256_end(&ctx,outputs);
    for(unsigned i=0;i<state.review.input_count;++i) {
        uint8_t script_code[26]={25,0x76,0xa9,20};
        static const uint8_t all[4]={1,0,0,0};
        bwt_psbt_input_review *r=&state.review.inputs[i];
        hash160(r->pubkey,script_code+4);
        script_code[24]=0x88;script_code[25]=0xac;put64(amount,r->value_sat);
        sha256_Init(&ctx);sha256_Update(&ctx,state.version,4);
        sha256_Update(&ctx,prevouts,32);sha256_Update(&ctx,sequences,32);
        sha256_Update(&ctx,state.inputs[i].outpoint,36);sha256_Update(&ctx,script_code,26);
        sha256_Update(&ctx,amount,8);sha256_Update(&ctx,state.inputs[i].sequence,4);
        sha256_Update(&ctx,outputs,32);sha256_Update(&ctx,state.locktime,4);sha256_Update(&ctx,all,4);
        hash256_end(&ctx,r->sighash_all);memzero(script_code,sizeof script_code);
    }
    memzero(prevouts,sizeof prevouts);memzero(sequences,sizeof sequences);
    memzero(outputs,sizeof outputs);memzero(amount,sizeof amount);
}

bwt_psbt_result bwt_psbt_review_open(const uint8_t *psbt,size_t length,
    const char *tpub,const uint8_t fingerprint[4],bwt_psbt_review *out) {
    bwt_psbt_review_clear();if(out)memzero(out,sizeof *out);
    bwt_psbt_result error=BWT_PSBT_BAD_ARGUMENT;size_t account_len=0;
    if(!psbt || !tpub || !fingerprint || !out)goto fail;
    if(length>sizeof psbt_bytes){error=BWT_PSBT_LIMIT;goto fail;}
    if(length<6){error=BWT_PSBT_ENCODING;goto fail;}
    while(account_len<BWT_PSBT_TPUB_CAPACITY && tpub[account_len])++account_len;
    if(account_len==BWT_PSBT_TPUB_CAPACITY){error=BWT_PSBT_ACCOUNT;goto fail;}
    if(hdnode_deserialize_public(tpub,UINT32_C(0x0488b21e),"secp256k1",
            &state.account,&state.account_parent_fingerprint)!=0 || state.account.depth!=3 ||
            state.account.child_num!=UINT32_C(0x80000000)) {
        error=BWT_PSBT_ACCOUNT;goto fail;
    }
    memcpy(state.fingerprint,fingerprint,4);
    memcpy(psbt_bytes,psbt,length);state.length=length;
    if(memcmp(psbt_bytes,"psbt\xff",5)){error=BWT_PSBT_ENCODING;goto fail;}
    cursor c={psbt_bytes+5,psbt_bytes+length};
    error=map(&c,0,0);if(error!=BWT_PSBT_OK)goto fail;
    error=unsigned_transaction();if(error!=BWT_PSBT_OK)goto fail;
    for(unsigned i=0;i<state.review.input_count;++i) {
        error=map(&c,1,i);if(error!=BWT_PSBT_OK)goto fail;
    }
    for(unsigned i=0;i<state.review.output_count;++i) {
        error=map(&c,2,i);if(error!=BWT_PSBT_OK)goto fail;
    }
    if(c.p!=c.end){error=BWT_PSBT_ENCODING;goto fail;}
    error=verify_inputs_outputs();if(error!=BWT_PSBT_OK)goto fail;
    sighashes();sha256_Raw(psbt_bytes,state.length,state.review.psbt_sha256);
    SHA256_CTX binding;
    static const uint8_t domain[]="BWT-PSBT-REVIEW-v1-MAINNET-84h0h0h";
    sha256_Init(&binding);sha256_Update(&binding,domain,sizeof domain);
    sha256_Update(&binding,fingerprint,4);sha256_Update(&binding,(const uint8_t *)tpub,account_len+1);
    sha256_Update(&binding,state.review.psbt_sha256,32);sha256_Final(&binding,state.review.review_id);
    memzero(&binding,sizeof binding);state.ready=true;*out=state.review;return BWT_PSBT_OK;
fail:
    bwt_psbt_review_clear();return error;
}
bool bwt_psbt_review_get(bwt_psbt_review *out) {
    if(!out)return false;
    memzero(out,sizeof *out);if(!state.ready)return false;*out=state.review;return true;
}
bool bwt_psbt_review_matches(const bwt_psbt_review *trusted) {
    return trusted && state.ready && !memcmp(trusted,&state.review,sizeof state.review);
}
bool bwt_psbt_review_copy(const uint8_t id[32],uint8_t *out,size_t capacity,size_t *length) {
    if(out)memzero(out,capacity);
    if(length)*length=0;
    if(!id || !out || !length || !state.ready || capacity<state.length)return false;
    unsigned diff=0;for(unsigned i=0;i<32;++i)diff|=id[i]^state.review.review_id[i];
    if(diff)return false;
    memcpy(out,psbt_bytes,state.length);*length=state.length;return true;
}
static bool bound_id(const uint8_t id[32]) {
    if(!id || !state.ready)return false;
    unsigned diff=0;for(unsigned i=0;i<32;++i)diff|=id[i]^state.review.review_id[i];
    return diff==0;
}
bool bwt_psbt_review_size(const uint8_t id[32],size_t *length) {
    if(length)*length=0;
    if(!length || !bound_id(id))return false;
    uint8_t hash[32];sha256_Raw(psbt_bytes,state.length,hash);
    bool ok=!memcmp(hash,state.review.psbt_sha256,sizeof hash);
    memzero(hash,sizeof hash);if(ok)*length=state.length;return ok;
}
bool bwt_psbt_review_read(const uint8_t id[32],size_t offset,uint8_t *out,size_t count) {
    if(out && count<=BWT_PSBT_MAX_BYTES)memzero(out,count);
    if(!out || count>BWT_PSBT_MAX_BYTES || !bound_id(id) ||
       offset>state.length || count>state.length-offset)return false;
    memcpy(out,psbt_bytes+offset,count);return true;
}
