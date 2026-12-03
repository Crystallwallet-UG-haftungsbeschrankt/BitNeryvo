#include "wallet_signing.h"
#include "memzero.h"
#include "sha2.h"
#include <string.h>
#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1 || !defined(BWT_PSBT_SIGNING) || BWT_PSBT_SIGNING != 1
#error "Signing is restricted to the explicitly enabled development build"
#endif

static uint32_t sequence;
static bool credential_mismatch;
bool bwt_signing_credential_mismatch(void) {return credential_mismatch;}
static struct {
    bwt_signing_ticket ticket;
    bwt_psbt_review review;
    bwt_hd_signatures signatures;
    size_t length;
    uint32_t opened_ms,secret_operation_ms;
    bool ready,approved,secret_operation,secret_consumed;
} state;

void bwt_signing_clear(void) {
    memzero(&state,sizeof state);bwt_psbt_review_clear();credential_mismatch=false;
}
static bool context_ok(const bwt_signing_context *c) {
    return c && c->gates_ok && c->session_id && c->session_id!=UINT32_MAX &&
        c->generation && c->generation!=UINT32_MAX;
}
static bool live(const bwt_signing_context *c) {
    return state.ready && context_ok(c) &&
        c->session_id==state.ticket.session_id && c->generation==state.ticket.generation &&
        (uint32_t)(c->now_ms-state.opened_ms)<BWT_SIGNING_REVIEW_MS &&
        (!state.secret_operation ||
         (uint32_t)(c->now_ms-state.secret_operation_ms)<BWT_SIGNING_SECRET_OPERATION_MS);
}
void bwt_signing_tick(const bwt_signing_context *c) {
    if(!live(c))bwt_signing_clear();
}
static bool matches(const bwt_signing_ticket *t,const bwt_signing_context *c) {
    return t && live(c) && t->sequence==state.ticket.sequence &&
        t->session_id==state.ticket.session_id && t->generation==state.ticket.generation &&
        !memcmp(t->review_id,state.ticket.review_id,32);
}
static bool snapshot_ok(void) {
    return bwt_psbt_review_matches(&state.review);
}
static int hex(char c) {
    if(c>='0' && c<='9')return c-'0';
    if(c>='a' && c<='f')return c-'a'+10;
    return -1;
}
bwt_psbt_result bwt_signing_open(const uint8_t *psbt,size_t length,
    const bwt_hd_public *pub,const bwt_signing_context *c,
    bwt_signing_ticket *ticket,bwt_psbt_review *review) {
    bwt_signing_clear();
    if(ticket)memzero(ticket,sizeof *ticket);
    if(review)memzero(review,sizeof *review);
    if(sequence==UINT32_MAX)return BWT_PSBT_LIMIT;
    ++sequence;
    if(!context_ok(c) || !pub || !ticket || !review)return BWT_PSBT_BAD_ARGUMENT;
    uint8_t fingerprint[4];
    if(pub->master_fingerprint[8])return BWT_PSBT_ACCOUNT;
    for(unsigned i=0;i<4;++i) {
        int a=hex(pub->master_fingerprint[2*i]),b=hex(pub->master_fingerprint[2*i+1]);
        if(a<0 || b<0)return BWT_PSBT_ACCOUNT;
        fingerprint[i]=(uint8_t)((unsigned)a*16u+(unsigned)b);
    }
    bwt_psbt_result result=bwt_psbt_review_open(psbt,length,pub->account_tpub,
        fingerprint,&state.review);
    if(result!=BWT_PSBT_OK){bwt_signing_clear();return result;}
    state.ticket.session_id=c->session_id;state.ticket.generation=c->generation;
    state.ticket.sequence=sequence;
    memcpy(state.ticket.review_id,state.review.review_id,32);
    state.opened_ms=c->now_ms;state.ready=true;
    *ticket=state.ticket;*review=state.review;return BWT_PSBT_OK;
}
bool bwt_signing_get(const bwt_signing_ticket *t,const bwt_signing_context *c,
    bwt_psbt_review *review) {
    if(review)memzero(review,sizeof *review);
    if(!review || !matches(t,c) || !snapshot_ok()){bwt_signing_clear();return false;}
    *review=state.review;return true;
}
bool bwt_signing_approve(const bwt_signing_ticket *t,const bwt_signing_context *c) {
    if(!matches(t,c) || state.approved || state.secret_operation || !snapshot_ok()) {
        bwt_signing_clear();return false;
    }
    state.approved=true;return true;
}
static bool platform_context(bwt_signing_context *c) {
    *c=(bwt_signing_context){state.ticket.session_id,state.ticket.generation,0,false};
    c->gates_ok=bwt_signing_platform_gate(c->session_id,c->generation,&c->now_ms);
    return live(c);
}
static bool platform_live(void) {
    bwt_signing_context c;
    return platform_context(&c);
}
static bool operation_snapshot(const uint8_t digest[32]) {
    size_t length=0;
    return digest && !memcmp(digest,state.review.psbt_sha256,32) && snapshot_ok() &&
        bwt_psbt_review_size(state.ticket.review_id,&length) && length!=0;
}
bool bwt_signing_begin_secret_operation(const bwt_signing_ticket *t,
    const bwt_signing_context *c,const uint8_t digest[32]) {
    bwt_signing_context current;
    if(!matches(t,c) || !state.approved || state.secret_operation ||
       !operation_snapshot(digest) || !platform_context(&current)) {
        bwt_signing_clear();return false;
    }
    state.approved=false;
    state.secret_operation=true;state.secret_consumed=false;
    state.secret_operation_ms=current.now_ms;
    return true;
}
bool bwt_signing_secret_operation_live(const bwt_signing_ticket *t,
    const bwt_signing_context *c,const uint8_t digest[32]) {
    if(!matches(t,c) || !state.secret_operation || state.secret_consumed ||
       !operation_snapshot(digest) || !platform_live()) {
        bwt_signing_clear();return false;
    }
    return true;
}
/* Scan the already reviewed canonical map to its separator. No normalization:
 * all existing key/value bytes retain their exact encoding and order. */
static bool compact(size_t *p,uint64_t *n) {
    if(*p>=state.length)return false;
    uint8_t tag;
    if(!bwt_psbt_review_read(state.ticket.review_id,*p,&tag,1))return false;
    ++*p;
    if(tag<253){*n=tag;return true;}
    unsigned count=tag==253?2u:tag==254?4u:8u;
    if(count>state.length-*p)return false;
    uint64_t value=0;
    uint8_t encoded[8];
    if(!bwt_psbt_review_read(state.ticket.review_id,*p,encoded,count))return false;
    *p+=count;
    for(unsigned i=0;i<count;++i)value|=(uint64_t)encoded[i]<<(8*i);
    if((count==2 && value<253)||(count==4 && value<=65535)||
       (count==8 && value<=UINT32_MAX))return false;
    *n=value;return true;
}
static bool map_end(size_t *p,size_t *separator) {
    for(;;) {
        size_t start=*p;uint64_t n;
        if(!compact(p,&n))return false;
        if(!n){*separator=start;return true;}
        if(n>state.length-*p)return false;
        *p+=(size_t)n;
        if(!compact(p,&n) || n>state.length-*p)return false;
        *p+=(size_t)n;
    }
}
static bool append(uint8_t *out,size_t cap,size_t *used,const uint8_t *p,size_t n) {
    if(*used>cap || n>cap-*used)return false;
    memcpy(out+*used,p,n);*used+=n;return true;
}
static bool append_snapshot(uint8_t *out,size_t cap,size_t *used,size_t offset,size_t n) {
    if(*used>cap || n>cap-*used ||
       !bwt_psbt_review_read(state.ticket.review_id,offset,out+*used,n))return false;
    *used+=n;return true;
}
static bool serialize(uint8_t *out,size_t cap,size_t *length) {
    size_t p=5,used=0,separator;
    if(state.length<5 || !map_end(&p,&separator) ||
       !append_snapshot(out,cap,&used,0,p))return false;
    for(unsigned i=0;i<state.review.input_count;++i) {
        size_t start=p;
        if(!map_end(&p,&separator) ||
           !append_snapshot(out,cap,&used,start,separator-start))return false;
        uint8_t entry[108];size_t n=state.signatures.length[i];
        if(n<8 || n>71)return false; /* low-S DER is at most 71 bytes */
        entry[0]=34;entry[1]=2;
        memcpy(entry+2,state.review.inputs[i].pubkey,33);
        entry[35]=(uint8_t)(n+1);memcpy(entry+36,state.signatures.der[i],n);
        entry[36+n]=1; /* SIGHASH_ALL, exactly as reviewed. */
        if(!append(out,cap,&used,entry,37+n))return false;
        static const uint8_t end=0;
        if(!append(out,cap,&used,&end,1))return false;
    }
    if(!append_snapshot(out,cap,&used,p,state.length-p))return false;
    *length=used;return true;
}
bool bwt_signing_execute(const bwt_signing_ticket *t,const bwt_signing_context *c,
    const uint8_t entropy[32],uint8_t *out,size_t cap,size_t *length) {
    return bwt_signing_execute_passphrase(t,c,entropy,"",0,false,out,cap,length);
}
static bool secret_work_gate(void *unused) {
    (void)unused;
    return state.secret_operation && state.secret_consumed &&
        operation_snapshot(state.review.psbt_sha256) && platform_live();
}
bool bwt_signing_execute_passphrase(const bwt_signing_ticket *t,const bwt_signing_context *c,
    const uint8_t entropy[32],const char *passphrase,size_t passphrase_len,
    bool passphrase_required,uint8_t *out,size_t cap,size_t *length) {
    bool ok=false,mismatch=false;size_t used=0,checked_length=0;
    credential_mismatch=false;
    if(out && cap<=BWT_SIGNING_MAX_RESULT)memzero(out,cap);
    if(length)*length=0;
    if(!out || !length || !entropy || !cap || cap>BWT_SIGNING_MAX_RESULT ||
       !bwt_hd_passphrase_valid(passphrase,passphrase_len) ||
       (passphrase_required && !passphrase_len) ||
       !matches(t,c))goto done;
#if defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
    if(!state.secret_operation || state.secret_consumed)goto done;
#else
    if(!state.approved && !(state.secret_operation && !state.secret_consumed))goto done;
#endif
    state.approved=false; /* consume before platform/secret work, even on failure */
    state.secret_consumed=true;
    if(!snapshot_ok() || !platform_live() ||
       !bwt_psbt_review_size(state.ticket.review_id,&state.length))goto done;
    if(state.length+(size_t)state.review.input_count*108u>cap)goto done;
    bool signed_ok;
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
    if(!state.secret_operation) {
        signed_ok=bwt_hd_sign_review_passphrase(entropy,32,passphrase,passphrase_len,
            state.ticket.review_id,&state.signatures);
    } else
#endif
    {
        signed_ok=bwt_hd_sign_review_authorized(entropy,32,passphrase,passphrase_len,
            state.ticket.review_id,&state.signatures,secret_work_gate,NULL);
    }
    mismatch=!signed_ok && bwt_hd_sign_credential_mismatch();
    if(!signed_ok ||
       state.signatures.count!=state.review.input_count || !snapshot_ok() || !platform_live() ||
       !bwt_psbt_review_size(state.ticket.review_id,&checked_length) || checked_length!=state.length)goto done;
    if(!serialize(out,cap,&used) || !platform_live())goto done;
    *length=used;ok=true;
done:
    if(!ok && out && cap<=BWT_SIGNING_MAX_RESULT)memzero(out,cap);
    bwt_signing_clear();credential_mismatch=mismatch;return ok;
}
