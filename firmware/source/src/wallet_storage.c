/* On-demand persistent-wallet controller. Single Secure main-loop caller. */
#include "wallet_storage.h"
#include "wallet_bip39.h"
#include "attempt_lock/bw_attempt.h"
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "wallet_vault_rp2350.h"
#endif
#include "memzero.h"
#include "sha2.h"
#include "consteq.h"
#include <string.h>

#define PRIVATE_SCOPE_MS 90000u
static struct {
    bw_wallet_session *session;
    bw_vault_io io; /* Public capabilities, never a password/key cache. */
    bw_vault vault;
    bw_vault_payload quarantine;
    uint8_t record_digest[32]; /* Public authenticated ciphertext identity. */
    bw_storage_state state;
    bw_vault_result error;
    unsigned operation;
    uint32_t operation_start,unlock_start;
    bool initialized,quarantined,sealed,unlocking,record_bound;
} storage;
static struct {
    bool (*live)(void *);
    bool (*consume)(void *,const uint8_t[32],bool);
    void *context;
    uint32_t started;
    bw_vault_result result;
    bool active,ready,consuming;
} sign_scope;
static struct {
    bool (*live)(void *,uint32_t);
    void *context;
    char text[33];
    char phrase[BW_VAULT_BIP39_MAX];
    uint8_t phrase_length;
    uint32_t started;
    bw_storage_manage_action action;
    bw_vault_result result;
    bool active,mutating;
} manage_scope;
static bw_attempt attempts;
static uint64_t attempt_ticket,attempt_clock;
static uint32_t attempt_last;
static uint32_t (*attempt_read_clock)(void);
void bw_storage_auth_clock(uint32_t (*read_now)(void)) {attempt_read_clock=read_now;}
static bool attempt_active,attempt_initialized,attempt_fault;
static uint64_t auth_now(uint32_t now) {
    if(attempt_read_clock)now=attempt_read_clock();
    uint32_t elapsed=now-attempt_last;
    if(elapsed>UINT32_C(0x7fffffff)){attempt_fault=true;return attempt_clock;}
    attempt_clock+=elapsed;attempt_last=now;return attempt_clock;
}
uint32_t bw_storage_auth_wait_ms(uint32_t now) {
    if(attempt_read_clock)now=attempt_read_clock();
    if(!attempt_initialized || attempt_fault)return UINT32_MAX;
    uint32_t elapsed=now-attempt_last;
    if(elapsed>UINT32_C(0x7fffffff))return UINT32_MAX;
    uint64_t n=bw_attempt_remaining_ms(&attempts,attempt_clock+elapsed);
    return n>UINT32_MAX?UINT32_MAX:(uint32_t)n;
}
static bool auth_begin(uint32_t now) {
    uint64_t clock=auth_now(now);
    if(!attempt_initialized || attempt_fault)return false;
    if(attempt_active)return bw_attempt_tick(&attempts,clock)==BW_ATTEMPT_ACTIVE;
    bw_attempt_status status=bw_attempt_begin(&attempts,clock,&attempt_ticket);
    attempt_active=status==BW_ATTEMPT_ACTIVE;
    if(status!=BW_ATTEMPT_ACTIVE && status!=BW_ATTEMPT_LOCKED)attempt_fault=true;
    return attempt_active;
}
static bool auth_finish(bw_attempt_outcome outcome,uint32_t now) {
    uint64_t clock=auth_now(now);
    if(attempt_fault)return false;
    if(!attempt_active)return true;
    bw_attempt_status status=bw_attempt_finish(&attempts,attempt_ticket,outcome,clock);
    attempt_active=false;attempt_ticket=0;
    if(status!=BW_ATTEMPT_READY && status!=BW_ATTEMPT_LOCKED)attempt_fault=true;
    return !attempt_fault;
}
static bool auth_wrong(uint32_t now) {return auth_finish(BW_ATTEMPT_WRONG,now);}
static void auth_cancel(void) {(void)auth_finish(BW_ATTEMPT_CANCEL,attempt_last);}
static void auth_attach(void) {
    if(!storage.session || !storage.session->core)return;
    storage.session->core->auth_begin=auth_begin;
    storage.session->core->auth_wrong=auth_wrong;
    storage.session->core->auth_wait=bw_storage_auth_wait_ms;
}
/* Trusted synchronous consume callback: only an actual known-account mismatch
 * may classify a failed SIGN as a wrong BIP39 credential. Other faults cancel. */
void bw_storage_sign_credential_wrong(void) {
    if(sign_scope.active && sign_scope.ready && sign_scope.consuming)
        (void)auth_wrong(attempt_last);
}
enum { OP_NONE=0,OP_OPEN,OP_CREATE };
static void relock(void);
static void manage_forget(bw_vault_result result) {
    memzero(&manage_scope,sizeof manage_scope);manage_scope.result=result;
}
static void record_forget(void) {
    memzero(storage.record_digest,sizeof storage.record_digest);storage.record_bound=false;
}
static void record_bind(void) {
    sha256_Raw(storage.vault.record,sizeof storage.vault.record,storage.record_digest);
    storage.record_bound=true;
}
static bool record_matches(void) {
    uint8_t digest[32];
    sha256_Raw(storage.vault.record,sizeof storage.vault.record,digest);
    bool ok=storage.record_bound && consteq(digest,storage.record_digest,sizeof digest);
    memzero(digest,sizeof digest);return ok;
}

static bool authenticated(void) {
    bw_wallet_session *s=storage.session;
    return storage.initialized && s && s->core && s->core->initialized &&
        s->core->state==BW_WALLET_READY && s->core->boot.usb_disabled &&
        s->core->boot.boundary_readback_ok;
}
static bool complete_wallet(void) {
    bw_wallet_session *s=storage.session;
    return authenticated() && s->has_wallet && s->backup_checked &&
        s->phase==BW_SESSION_WALLET_READY;
}
static bool text_valid(const char text[33]) {
    size_t n=0,glyphs=0;
    while(n<33 && text[n])n++;
    if(n==33)return false;
    if(!n)return true;
    if(text[0]==' ' || text[n-1]==' ')return false;
    for(size_t i=0;i<n;) {
        unsigned char c=(unsigned char)text[i++];
        if(++glyphs>16)return false;
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
           c==' '||c=='-'||c=='_'||c=='.')continue;
        if(c!=0xc3u||i==n)return false;
        c=(unsigned char)text[i++];
        if(c!=0x84u&&c!=0x96u&&c!=0x9cu&&c!=0xa4u&&c!=0xb6u&&c!=0xbcu&&c!=0x9fu)return false;
    }
    return true;
}
static bool payload_valid(const bw_vault_payload *p) {
    if(p->pin_length<BW_WALLET_PIN_MIN||p->pin_length>BW_WALLET_PIN_MAX||
       !text_valid(p->wallet_name)||!text_valid(p->recognition_word))return false;
    if(p->bip39_passphrase_stored) {
        if(!p->bip39_passphrase_required || !p->bip39_passphrase_length ||
           !bwt_hd_passphrase_valid(p->bip39_passphrase,p->bip39_passphrase_length))return false;
    } else if(p->bip39_passphrase_length)return false;
    for(size_t i=0;i<p->pin_length;i++)if(p->pin[i]<'0'||p->pin[i]>'9')return false;
    for(size_t i=p->pin_length;i<sizeof p->pin;i++)if(p->pin[i])return false;
    return true;
}
static void sign_finish(bw_vault_result result) {
    if(sign_scope.active) {
        bw_vault_clear(&storage.vault);
        memzero(&storage.quarantine,sizeof storage.quarantine);
    }
    memzero(&sign_scope,sizeof sign_scope);
    sign_scope.result=result;
}
bool bw_storage_sign_stored_phrase(char out[BW_VAULT_BIP39_MAX+1u],size_t *length) {
    if(out)memzero(out,BW_VAULT_BIP39_MAX+1u);
    if(length)*length=0;
    if(!out || !length || !sign_scope.active || !sign_scope.ready || !sign_scope.consuming ||
       !storage.quarantine.bip39_passphrase_stored)return false;
    size_t n=storage.quarantine.bip39_passphrase_length;
    if(!n || n>BW_VAULT_BIP39_MAX || !bwt_hd_passphrase_valid(storage.quarantine.bip39_passphrase,n))return false;
    memcpy(out,storage.quarantine.bip39_passphrase,n);*length=n;return true;
}
void bw_storage_sign_cancel(void) {if(sign_scope.active)auth_cancel();sign_finish(BW_VAULT_DENIED);}
bool bw_storage_sign_active(void) {return sign_scope.active;}
bw_vault_result bw_storage_sign_result(void) {return sign_scope.result;}
unsigned bw_storage_sign_progress(void) {
    if(!sign_scope.active || storage.vault.remaining>BW_VAULT_ITERATIONS)return 0;
    return sign_scope.ready?100u:
        (unsigned)((BW_VAULT_ITERATIONS-storage.vault.remaining)*90u/BW_VAULT_ITERATIONS);
}
static void forget_storage_secrets(void) {
    bw_vault_clear(&storage.vault);
    memzero(&storage.quarantine,sizeof storage.quarantine);
    storage.quarantined=false;storage.operation=OP_NONE;storage.unlocking=false;
}
static void fault(bw_vault_result error) {
    auth_cancel();
    bw_storage_sign_cancel();manage_forget(error);forget_storage_secrets();record_forget();storage.sealed=false;
    storage.state=BW_STORAGE_ERROR;storage.error=error;
    if(storage.session && storage.session->core) {
        bw_wallet_boundary_failure(storage.session->core);
        bw_session_poweroff(storage.session);
    }
}
void bw_storage_abort(void) { fault(BW_VAULT_DENIED); }
bool bw_storage_init(bw_wallet_session *s,const bw_vault_io *io) {
    bw_storage_sign_cancel();
    manage_forget(BW_VAULT_DENIED);
    memzero(&storage,sizeof storage);storage.session=s;storage.state=BW_STORAGE_ERROR;
    if(!s||!s->core||!s->core->initialized||s->has_wallet)return false;
    storage.error=bw_vault_init(&storage.vault,io);
    storage.initialized=true;
    if(storage.error==BW_VAULT_EMPTY)storage.state=BW_STORAGE_EMPTY;
    else if(storage.error==BW_VAULT_LOCKED)storage.state=BW_STORAGE_LOCKED;
    else {fault(storage.error);return false;}
    storage.io=*io;
    attempt_last=s->core->last_now_ms;attempt_clock=attempt_last;
    attempt_active=attempt_fault=false;attempt_ticket=0;
    bw_attempt_status ast;
#if defined(BWT_R5_AB) && BWT_R5_AB
    bw_attempt_io aio;
    if(!bw_vault_rp2350_attempt_io(&aio)){fault(BW_VAULT_IO);return false;}
    ast=bw_attempt_init(&attempts,&aio,attempt_clock);
#else
    ast=bw_attempt_init(&attempts,NULL,attempt_clock);
#endif
    attempt_initialized=ast==BW_ATTEMPT_READY || ast==BW_ATTEMPT_LOCKED;
    if(!attempt_initialized){attempt_fault=true;fault(BW_VAULT_IO);return false;}
    auth_attach();return true;
}
bw_storage_state bw_storage_status(void) {return storage.state;}
bw_vault_result bw_storage_last_error(void) {return storage.error;}
unsigned bw_storage_progress(void) {
    if(storage.state!=BW_STORAGE_BUSY)return 0;
    if(storage.vault.remaining>BW_VAULT_ITERATIONS)return 0;
    return (unsigned)((BW_VAULT_ITERATIONS-storage.vault.remaining)*90u/BW_VAULT_ITERATIONS);
}
static bool snapshot(bw_vault_payload *p) {
    memzero(p,sizeof *p);
    if(!complete_wallet() || storage.session->public_only)return false;
    bw_wallet_session *s=storage.session;
    memcpy(p->entropy,s->entropy,32);
    memcpy(p->wallet_name,s->wallet_name,33);
    memcpy(p->recognition_word,s->recognition_word,33);
    p->pin_length=s->core->pin_len;
    memcpy(p->pin,s->core->pin,sizeof p->pin);
    p->bip39_passphrase_required=s->bip39_passphrase_required;
    p->bip39_passphrase_stored=s->bip39_passphrase_stored;
    if(p->bip39_passphrase_stored) {
        p->bip39_passphrase_length=s->bip39_passphrase_len;
        if(!p->bip39_passphrase_length || p->bip39_passphrase_length>BW_VAULT_BIP39_MAX)return false;
        memcpy(p->bip39_passphrase,s->bip39_passphrase,p->bip39_passphrase_length);
    }
    return payload_valid(p);
}
static void started(unsigned operation,uint32_t now) {
    storage.operation=operation;storage.operation_start=now;
    storage.state=BW_STORAGE_BUSY;storage.error=BW_VAULT_OK;
    storage.session->export_pending=false;
    if(authenticated())storage.session->core->activity_ms=now;
}
bool bw_storage_open(const char *passphrase,size_t length,uint32_t now) {
    if(!storage.initialized||storage.state!=BW_STORAGE_LOCKED||sign_scope.active)return false;
    if(!bw_vault_password_valid(passphrase,length)){storage.error=BW_VAULT_INPUT;return false;}
    if(!auth_begin(now)){storage.error=BW_VAULT_DENIED;if(attempt_fault)fault(BW_VAULT_IO);return false;}
    bw_vault_result r=bw_vault_start_open(&storage.vault,passphrase,length);
    if(r!=BW_VAULT_BUSY){auth_cancel();storage.error=r;return false;}
    started(OP_OPEN,now);return true;
}
bool bw_storage_create(const char *passphrase,size_t length,uint32_t now) {
    bw_vault_payload p;
    if(storage.state!=BW_STORAGE_EMPTY||!snapshot(&p)) {
        memzero(&p,sizeof p);return false;
    }
    bw_vault_result r=bw_vault_start_create(&storage.vault,&p,passphrase,length);
    memzero(&p,sizeof p);
    if(r!=BW_VAULT_BUSY){
        storage.error=r;
        if(r!=BW_VAULT_INPUT&&r!=BW_VAULT_DENIED)fault(r);
        return false;
    }
    started(OP_CREATE,now);return true;
}
bool bw_storage_delete(uint32_t now) {
    /* No PIN-only or implicit delete. Only the fresh maintenance scope below. */
    (void)now;return false;
}
static bool seal_public(void) {
    uint32_t now=attempt_read_clock?attempt_read_clock():attempt_last;
    if(storage.unlocking && (uint32_t)(now-storage.unlock_start)>=PRIVATE_SCOPE_MS)return false;
    if(!complete_wallet() || !bw_session_enter_public_mode(storage.session) ||
       !auth_finish(BW_ATTEMPT_SUCCESS,attempt_last))return false;
    forget_storage_secrets();storage.sealed=true;storage.state=BW_STORAGE_READY;
    storage.error=BW_VAULT_OK;return true;
}
static void relock(void) {
    auth_cancel();
    bw_storage_sign_cancel();manage_forget(BW_VAULT_DENIED);forget_storage_secrets();record_forget();storage.sealed=false;
    bw_session_poweroff(storage.session);
    bw_wallet_core *c=storage.session->core;
    memzero(c->pin,sizeof c->pin);memzero(c->pending_pin,sizeof c->pending_pin);
    c->pin_len=c->pending_len=0;c->pin_set=false;c->public_only=false;
    c->state=BW_WALLET_LOCKED;
    storage.error=bw_vault_init(&storage.vault,&storage.io);
    if(storage.error!=BW_VAULT_LOCKED){fault(storage.error);return;}
    storage.state=BW_STORAGE_LOCKED;
}
void bw_storage_lock_session(void) {
    if(!storage.initialized || !storage.session || !storage.session->core)return;
    /* A fault must never be downgraded into a recoverable lock. This path
     * clears only RAM and re-reads slots: no erase/program callback occurs. */
    if(storage.state==BW_STORAGE_ERROR || storage.session->core->state==BW_WALLET_BLOCKED) {
        fault(storage.state==BW_STORAGE_ERROR?storage.error:BW_VAULT_DENIED);return;
    }
    relock();
}
static void sign_relock(bw_vault_result result) {
    bw_storage_lock_session();
    sign_scope.result=result;
    if(storage.state!=BW_STORAGE_ERROR)storage.error=result;
}
bool bw_storage_manage_active(void) {return manage_scope.active;}
bool bw_storage_manage_matches(bw_storage_manage_action action,const char text[33]) {
    if(!manage_scope.active || manage_scope.action!=action)return false;
    return action==BW_STORAGE_MANAGE_DELETE || action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE ||
        action==BW_STORAGE_MANAGE_PASSPHRASE_CLEAR ||
        (text && text_valid(text) && !strcmp(text,manage_scope.text));
}
bw_vault_result bw_storage_manage_result(void) {return manage_scope.result;}
unsigned bw_storage_manage_progress(void) {
    if(!manage_scope.active || storage.vault.remaining>BW_VAULT_ITERATIONS)return 0;
    return manage_scope.mutating?95u:
        (unsigned)((BW_VAULT_ITERATIONS-storage.vault.remaining)*90u/BW_VAULT_ITERATIONS);
}
void bw_storage_manage_cancel(void) {
    if(!manage_scope.active)return;
    bool relock_required=manage_scope.mutating || !authenticated();
    auth_cancel();
    manage_forget(BW_VAULT_DENIED);forget_storage_secrets();
    if(relock_required)relock();
    else {storage.state=BW_STORAGE_READY;storage.error=BW_VAULT_DENIED;}
}
static bool manage_begin(bw_storage_manage_action action,const char text[33],
    const char *passphrase,size_t length,uint32_t now,bool (*live)(void *,uint32_t),void *context) {
    if(manage_scope.active || sign_scope.active)return false;
    manage_forget(BW_VAULT_DENIED);
    if(storage.state!=BW_STORAGE_READY || !storage.sealed || !complete_wallet() ||
       !storage.session->public_only || !live || !live(context,now))return false;
    if(action!=BW_STORAGE_MANAGE_NAME && action!=BW_STORAGE_MANAGE_RECOGNITION &&
       action!=BW_STORAGE_MANAGE_DELETE && action!=BW_STORAGE_MANAGE_PASSPHRASE_SAVE &&
       action!=BW_STORAGE_MANAGE_PASSPHRASE_CLEAR)return false;
    if(action<=BW_STORAGE_MANAGE_RECOGNITION && (!text || !text_valid(text))) {
        manage_scope.result=BW_VAULT_INPUT;return false;
    }
    bw_vault_result r=bw_vault_init(&storage.vault,&storage.io);
    if(r!=BW_VAULT_LOCKED){fault(r);return false;}
    if(!record_matches()){fault(BW_VAULT_CORRUPT);return false;}
    if(!bw_vault_password_valid(passphrase,length)) {
        bw_vault_clear(&storage.vault);manage_scope.result=sign_scope.result=BW_VAULT_INPUT;
        sign_scope.active=false;return false;
    }
    if(!auth_begin(now)) {
        bw_vault_clear(&storage.vault);sign_scope.active=false;
        manage_scope.result=sign_scope.result=BW_VAULT_DENIED;
        if(attempt_fault)fault(BW_VAULT_IO);
        return false;
    }
    r=bw_vault_start_open(&storage.vault,passphrase,length);
    if(r!=BW_VAULT_BUSY) {
        auth_cancel();bw_vault_clear(&storage.vault);manage_scope.result=r;return false;
    }
    manage_scope.action=action;
    if(action<=BW_STORAGE_MANAGE_RECOGNITION)memcpy(manage_scope.text,text,strlen(text));
    manage_scope.live=live;manage_scope.context=context;manage_scope.started=now;
    manage_scope.active=true;manage_scope.result=BW_VAULT_BUSY;
    storage.state=BW_STORAGE_MANAGING;storage.error=BW_VAULT_OK;
    storage.session->export_pending=false;
    storage.session->core->activity_ms=now;
    return true;
}
bool bw_storage_manage_begin(bw_storage_manage_action action,const char text[33],
    const char *password,size_t length,uint32_t now,bool (*live)(void *,uint32_t),void *context) {
    if(action>BW_STORAGE_MANAGE_DELETE)return false;
    return manage_begin(action,text,password,length,now,live,context);
}
bool bw_storage_manage_passphrase_begin(bool store,const char *phrase,size_t phrase_length,
    const char *password,size_t password_length,uint32_t now,
    bool (*live)(void *,uint32_t),void *context) {
    if(!storage.session || !storage.session->bip39_passphrase_required ||
       (store && (!phrase_length || !bwt_hd_passphrase_valid(phrase,phrase_length))) ||
       (!store && (phrase_length || !storage.session->bip39_passphrase_stored)))return false;
    if(!manage_begin(store?BW_STORAGE_MANAGE_PASSPHRASE_SAVE:BW_STORAGE_MANAGE_PASSPHRASE_CLEAR,
        NULL,password,password_length,now,live,context))return false;
    if(store){memcpy(manage_scope.phrase,phrase,phrase_length);manage_scope.phrase_length=(uint8_t)phrase_length;}
    return true;
}
static void manage_tick(uint32_t now) {
    if(!manage_scope.active)return;
    if(!storage.sealed || !complete_wallet() || !storage.session->public_only ||
       (uint32_t)(now-manage_scope.started)>=PRIVATE_SCOPE_MS ||
       !manage_scope.live(manage_scope.context,now)) {
        /* Revoked/expired authority during an admitted operation is terminal
         * for this session, even before the first flash mutation. */
        bw_storage_lock_session();return;
    }
    bw_vault_result r=bw_vault_step(&storage.vault);
    if(r==BW_VAULT_BUSY)return;
    if(!manage_scope.mutating) {
        if(r==BW_VAULT_AUTH) {
            if(!auth_wrong(now)){fault(BW_VAULT_IO);return;}
            bw_vault_clear(&storage.vault);manage_forget(r);
            storage.state=BW_STORAGE_READY;storage.error=r;return;
        }
        if(r!=BW_VAULT_OK || !storage.vault.payload_available ||
           !payload_valid(&storage.vault.payload) ||
           storage.vault.payload.bip39_passphrase_required!=storage.session->bip39_passphrase_required) {
            fault(r==BW_VAULT_OK?BW_VAULT_CORRUPT:r);return;
        }
        /* The authenticated payload stays internal. Encrypt within this same
         * tick, so no plaintext survives until the next UI/main-loop step. */
        if(manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE ||
           manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_CLEAR) {
            bool save=manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE;
            if(save) {
                bwt_hd_public derived={0};
                bool match=bwt_hd_open_entropy_passphrase(storage.vault.payload.entropy,32,
                    manage_scope.phrase,manage_scope.phrase_length,&derived) &&
                    !memcmp(&derived,&storage.session->public_data,sizeof derived);
                memzero(&derived,sizeof derived);
                if(!match && !auth_wrong(now)){fault(BW_VAULT_IO);return;}
                if(!match || !bw_session_enter_public_mode(storage.session)) {
                    bw_storage_lock_session();return;
                }
            }
            if(attempt_read_clock)now=attempt_read_clock();
            if((uint32_t)(now-manage_scope.started)>=PRIVATE_SCOPE_MS ||
               !manage_scope.live(manage_scope.context,now) ||
               !auth_finish(BW_ATTEMPT_SUCCESS,now)){fault(BW_VAULT_DENIED);return;}
            bw_vault_payload *p=&storage.vault.payload;
            memzero(p->bip39_passphrase,sizeof p->bip39_passphrase);
            p->bip39_passphrase_stored=save;
            p->bip39_passphrase_length=save?manage_scope.phrase_length:0;
            if(save)memcpy(p->bip39_passphrase,manage_scope.phrase,manage_scope.phrase_length);
            memzero(manage_scope.phrase,sizeof manage_scope.phrase);manage_scope.phrase_length=0;
            r=bw_vault_start_update(&storage.vault,p);
        } else {
            if(attempt_read_clock)now=attempt_read_clock();
            if((uint32_t)(now-manage_scope.started)>=PRIVATE_SCOPE_MS ||
               !manage_scope.live(manage_scope.context,now) ||
               !auth_finish(BW_ATTEMPT_SUCCESS,now)){fault(BW_VAULT_DENIED);return;}
            if(manage_scope.action==BW_STORAGE_MANAGE_DELETE)r=bw_vault_start_delete(&storage.vault);
            else r=bw_vault_start_metadata_update(&storage.vault,
            manage_scope.action==BW_STORAGE_MANAGE_NAME?manage_scope.text:NULL,
            manage_scope.action==BW_STORAGE_MANAGE_RECOGNITION?manage_scope.text:NULL);
        }
        if(r!=BW_VAULT_BUSY){fault(r);return;}
        manage_scope.mutating=true;
        r=bw_vault_step(&storage.vault); /* Encryption only, no flash callback. */
        if(r!=BW_VAULT_BUSY)fault(r);
        return;
    }
    if(manage_scope.action==BW_STORAGE_MANAGE_DELETE && r==BW_VAULT_DELETED) {
        /* Tombstone is authenticated and committed BEFORE erasing the old
         * slot. Success here means erase callback completed, not just logical
         * deletion. Keep only the tombstone context for subsequent creation. */
        bw_wallet_core *c=storage.session->core;bw_wallet_boot boot=c->boot;
        bw_session_poweroff(storage.session);bw_wallet_init(c,&boot,now);auth_attach();
        memzero(&storage.quarantine,sizeof storage.quarantine);
        record_forget();storage.sealed=false;storage.state=BW_STORAGE_EMPTY;storage.error=r;
        manage_forget(r);return;
    }
    if(r!=BW_VAULT_OK){fault(r);return;}
    if(manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE ||
       manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_CLEAR)
        storage.session->bip39_passphrase_stored=manage_scope.action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE;
    else {
        char *target=manage_scope.action==BW_STORAGE_MANAGE_NAME?
            storage.session->wallet_name:storage.session->recognition_word;
        memcpy(target,manage_scope.text,33);
    }
    record_bind();
    bw_vault_clear(&storage.vault);manage_forget(BW_VAULT_OK);
    storage.state=BW_STORAGE_READY;storage.error=BW_VAULT_OK;
}
static void discard_setup(uint32_t now) {
    /* Never finish a flash operation after its local authority was lost.
     * Re-read only: an uncommitted/partial record is an error, not permission
     * to overwrite it. A fully committed record requires fresh authentication. */
    bw_wallet_core *c=storage.session->core;
    bw_wallet_boot boot=c->boot;
    bw_storage_sign_cancel();forget_storage_secrets();record_forget();storage.sealed=false;
    bw_session_poweroff(storage.session);
    bw_wallet_init(c,&boot,now);auth_attach();
    if(c->state==BW_WALLET_BLOCKED){fault(BW_VAULT_DENIED);return;}
    storage.error=bw_vault_init(&storage.vault,&storage.io);
    if(storage.error==BW_VAULT_EMPTY)storage.state=BW_STORAGE_EMPTY;
    else if(storage.error==BW_VAULT_LOCKED) {
        storage.state=BW_STORAGE_LOCKED;c->state=BW_WALLET_LOCKED;
    } else fault(storage.error);
}
static bool restore_after_pin(uint32_t now) {
    bw_wallet_session *s=storage.session;
    bw_vault_payload *p=&storage.quarantine;
    if(!storage.quarantined||!authenticated()||!payload_valid(p))return false;
    bw_session_poweroff(s);
    if((!p->bip39_passphrase_required || p->bip39_passphrase_stored) &&
       (!bwt_bip39_from_entropy(p->entropy,32,s->mnemonic,sizeof s->mnemonic)||
        !bwt_hd_open_entropy_passphrase(p->entropy,32,
            p->bip39_passphrase_stored?p->bip39_passphrase:"",
            p->bip39_passphrase_stored?p->bip39_passphrase_length:0,&s->public_data)))return false;
    memcpy(s->entropy,p->entropy,32);
    memcpy(s->wallet_name,p->wallet_name,33);
    memcpy(s->recognition_word,p->recognition_word,33);
    s->bip39_passphrase_required=p->bip39_passphrase_required;
    s->bip39_passphrase_stored=p->bip39_passphrase_stored;
    s->has_wallet=!p->bip39_passphrase_required || p->bip39_passphrase_stored;s->backup_checked=true;
    s->phase=p->bip39_passphrase_required && !p->bip39_passphrase_stored?
        BW_SESSION_PASSPHRASE_REQUIRED:BW_SESSION_WALLET_READY;
    memzero(p,sizeof *p);storage.quarantined=false;
    s->core->activity_ms=now;storage.state=BW_STORAGE_READY;
    if(s->has_wallet)return seal_public();
    /* A hidden-wallet phrase is entered only within this bounded initial
     * unlock scope. Its final derivation is sealed on the next storage tick. */
    return true;
}
static void finish_operation(bw_vault_result r,uint32_t now) {
    unsigned op=storage.operation;
    storage.operation=OP_NONE;storage.error=r;
    if(op==OP_OPEN&&r==BW_VAULT_AUTH) {
        if(!auth_wrong(now)){fault(BW_VAULT_IO);return;}
        storage.state=BW_STORAGE_LOCKED;return;
    }
    if(r==BW_VAULT_DELETED&&op==OP_OPEN) {
        if(!auth_finish(BW_ATTEMPT_SUCCESS,now)){fault(BW_VAULT_IO);return;}
        storage.state=BW_STORAGE_EMPTY;return;
    }
    if(r!=BW_VAULT_OK){fault(r);return;}
    if(op==OP_OPEN) {
        if(!bw_vault_take_payload(&storage.vault,&storage.quarantine)||
           !payload_valid(&storage.quarantine)) {fault(BW_VAULT_CORRUPT);return;}
        record_bind();
        /* No cached decryption key is needed even while waiting for the PIN. */
        bw_vault_clear(&storage.vault);
        bw_wallet_core *c=storage.session->core;
        memzero(c->pin,sizeof c->pin);memzero(c->pending_pin,sizeof c->pending_pin);
        memcpy(c->pin,storage.quarantine.pin,storage.quarantine.pin_length);
        c->pin_len=storage.quarantine.pin_length;c->pin_set=true;c->public_only=false;
        c->pending_len=0;c->failures=0;c->throttle_ms=0;
        c->state=BW_WALLET_LOCKED;c->last_now_ms=c->activity_ms=now;
        storage.quarantined=true;storage.state=BW_STORAGE_PIN_REQUIRED;
        storage.unlocking=true;storage.unlock_start=now;
    } else if(op==OP_CREATE) {
        record_bind();
        storage.state=BW_STORAGE_READY;
        if(!seal_public())fault(BW_VAULT_CORRUPT);
    } else fault(BW_VAULT_CORRUPT);
}
bool bw_storage_sign_begin(const char *passphrase,size_t length,uint32_t now,
    bool (*live)(void *),bool (*consume)(void *,const uint8_t[32],bool),void *context) {
    if(sign_scope.active || manage_scope.active)return false;
    sign_finish(BW_VAULT_DENIED);
    if(storage.state!=BW_STORAGE_READY || !storage.sealed || !complete_wallet() ||
       !storage.session->public_only || !live || !consume || !live(context))return false;
    /* Initial unlock/create and signing are mutually exclusive. Reuse the
     * one private vault/quarantine allocation rather than doubling Secure RAM. */
    sign_scope.active=true;
    bw_vault_result r=bw_vault_init(&storage.vault,&storage.io);
    if(r!=BW_VAULT_LOCKED){fault(r);return false;}
    if(!record_matches()){fault(BW_VAULT_CORRUPT);return false;}
    if(!bw_vault_password_valid(passphrase,length)) {
        bw_vault_clear(&storage.vault);manage_scope.result=sign_scope.result=BW_VAULT_INPUT;
        sign_scope.active=false;return false;
    }
    if(!auth_begin(now)) {
        bw_vault_clear(&storage.vault);sign_scope.active=false;
        manage_scope.result=sign_scope.result=BW_VAULT_DENIED;
        if(attempt_fault)fault(BW_VAULT_IO);
        return false;
    }
    r=bw_vault_start_open(&storage.vault,passphrase,length);
    if(r!=BW_VAULT_BUSY){auth_cancel();sign_finish(r);return false;}
    sign_scope.live=live;sign_scope.consume=consume;sign_scope.context=context;
    sign_scope.started=now;sign_scope.active=true;sign_scope.result=BW_VAULT_BUSY;
    storage.session->export_pending=false;
    return true;
}
static void sign_tick(uint32_t now) {
    if(!sign_scope.active)return;
    if(!storage.sealed || !complete_wallet() || !storage.session->public_only ||
       (uint32_t)(now-sign_scope.started)>=PRIVATE_SCOPE_MS ||
       !sign_scope.live(sign_scope.context)) {sign_relock(BW_VAULT_DENIED);return;}
    if(sign_scope.ready) {
        /* The previous tick authenticated the record and erased its key.
         * No private wallet state is restored in the public session. */
        sign_scope.consuming=true;
        bool ok=sign_scope.consume(sign_scope.context,storage.quarantine.entropy,
                                   storage.quarantine.bip39_passphrase_required);
        if(ok && !attempt_fault && auth_finish(BW_ATTEMPT_SUCCESS,now))sign_finish(BW_VAULT_OK);
        else if(attempt_fault)fault(BW_VAULT_IO);
        else sign_relock(BW_VAULT_DENIED);
        return;
    }
    bw_vault_result r=bw_vault_step(&storage.vault);
    if(r==BW_VAULT_BUSY)return;
    if(r!=BW_VAULT_OK) {
        /* A wrong password is indistinguishable from an AEAD tag failure
         * here; record identity was already bound to the public session.
         * Reject this attempt without claiming tampering. */
        if(r==BW_VAULT_AUTH) {
            if(!auth_wrong(now)){fault(BW_VAULT_IO);return;}
            sign_finish(r);
        }
        else fault(r);
        return;
    }
    if(!bw_vault_take_payload(&storage.vault,&storage.quarantine)||
       !payload_valid(&storage.quarantine)||
       storage.quarantine.bip39_passphrase_required!=storage.session->bip39_passphrase_required ||
       storage.quarantine.bip39_passphrase_stored!=storage.session->bip39_passphrase_stored) {
        fault(BW_VAULT_CORRUPT);return;
    }
    bw_vault_clear(&storage.vault);
    /* PIN and wallet metadata are not needed by the private operation. */
    memzero(storage.quarantine.pin,sizeof storage.quarantine.pin);
    storage.quarantine.pin_length=0;
    memzero(storage.quarantine.wallet_name,sizeof storage.quarantine.wallet_name);
    memzero(storage.quarantine.recognition_word,sizeof storage.quarantine.recognition_word);
    sign_scope.ready=true;
}
void bw_storage_tick(uint32_t now,bool boundary_ok) {
    if(!storage.initialized)return;
    if(!boundary_ok||!storage.session||!storage.session->core||
       bw_wallet_tick(storage.session->core,now)==BW_WALLET_BLOCKED) {fault(BW_VAULT_DENIED);return;}
    bw_attempt_status ast=bw_attempt_tick(&attempts,auth_now(now));
    if(attempt_fault || ast==BW_ATTEMPT_IO || ast==BW_ATTEMPT_INVALID ||
       ast==BW_ATTEMPT_UNINITIALIZED){attempt_fault=true;fault(BW_VAULT_IO);return;}
    if(ast==BW_ATTEMPT_LOCKED) {
        if(storage.state!=BW_STORAGE_LOCKED && storage.state!=BW_STORAGE_EMPTY)relock();
        return;
    }
    /* Main calls storage before UI/session: expire authority before any flash
     * step, without relying on a later session tick to notice inactivity. */
    if(storage.sealed && !authenticated()) {relock();return;}
    if(manage_scope.active) {manage_tick(now);return;}
    if(storage.unlocking && ((uint32_t)(now-storage.unlock_start)>=PRIVATE_SCOPE_MS ||
       (storage.state==BW_STORAGE_READY && !authenticated()))) {relock();return;}
    if(storage.state==BW_STORAGE_EMPTY &&
       (storage.session->core->state==BW_WALLET_LOCKED ||
        storage.session->core->state==BW_WALLET_THROTTLED)) {
        discard_setup(now);return;
    }
    if(storage.state==BW_STORAGE_BUSY) {
        if(storage.operation==OP_CREATE && !authenticated()) {discard_setup(now);return;}
        if((uint32_t)(now-storage.operation_start)>=PRIVATE_SCOPE_MS){fault(BW_VAULT_IO);return;}
        bw_vault_result r=bw_vault_step(&storage.vault);
        if(r!=BW_VAULT_BUSY)finish_operation(r,now);
        return;
    }
    if(storage.state==BW_STORAGE_PIN_REQUIRED && authenticated()) {
        if(!restore_after_pin(now))fault(BW_VAULT_CORRUPT);
        return;
    }
    if(storage.state==BW_STORAGE_READY && !storage.sealed && complete_wallet()) {
        if(!seal_public())fault(BW_VAULT_CORRUPT);
        return;
    }
    sign_tick(now);
}
