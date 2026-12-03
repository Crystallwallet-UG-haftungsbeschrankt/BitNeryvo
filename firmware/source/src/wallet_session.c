#include "wallet_session.h"
#include "wallet_bip39.h"
#include "wallet_entropy_rp2350.h"
#include "../vendor/trezor-crypto/bip39.h"
#include <string.h>

static void wipe(void *p, size_t n) { bw_entropy_clear(p,n); }
static bool ready(const bw_wallet_session *s) {
    return s && s->core && s->core->state == BW_WALLET_READY &&
           s->core->initialized && s->core->boot.usb_disabled &&
           s->core->boot.boundary_readback_ok;
}
static bool private_ready(const bw_wallet_session *s) {
    return ready(s) && !s->public_only && !s->core->public_only;
}
static void activity(bw_wallet_session *s, uint32_t now) {
    s->core->activity_ms=now;
}
void bw_session_local_activity(bw_wallet_session *s,uint32_t now) {
    if (ready(s)) activity(s,now);
}
static void clear_wallet(bw_wallet_session *s) {
    bwt_hd_clear();
    wipe(s->entropy,sizeof s->entropy);
    wipe(s->mnemonic,sizeof s->mnemonic);
    wipe(s->recovery,sizeof s->recovery);
    wipe(s->wallet_name,sizeof s->wallet_name);
    wipe(s->recognition_word,sizeof s->recognition_word);
    wipe(&s->public_data,sizeof s->public_data);
    bw_entropy_dice_clear(&s->dice);
    s->seen_pages=0; s->challenge_step=0; s->recovery_step=0;
    wipe(s->challenge_positions,sizeof s->challenge_positions);
    wipe(&s->entropy_report,sizeof s->entropy_report);
    s->generated_dice_count=0;
    s->has_wallet=false; s->backup_checked=false;s->public_only=false;
    s->bip39_passphrase_required=false;s->bip39_passphrase_stored=false;s->bip39_passphrase_len=0;
    s->export_pending=false;
    s->phase=BW_SESSION_EMPTY;
}
bool bw_session_enter_public_mode(bw_wallet_session *s) {
    if(!ready(s) || !s->has_wallet || !s->backup_checked ||
       s->phase!=BW_SESSION_WALLET_READY)return false;
    if(!bwt_hd_enter_public_mode() || !bw_wallet_enter_public_mode(s->core)) {
        clear_wallet(s);bw_wallet_boundary_failure(s->core);return false;
    }
    wipe(s->entropy,sizeof s->entropy);wipe(s->mnemonic,sizeof s->mnemonic);
    wipe(s->recovery,sizeof s->recovery);bw_entropy_dice_clear(&s->dice);
    wipe(s->challenge_positions,sizeof s->challenge_positions);
    s->seen_pages=0;s->challenge_step=s->recovery_step=0;
    s->bip39_passphrase_len=0;s->export_pending=false;s->public_only=true;
    return true;
}
void bw_session_init(bw_wallet_session *s, bw_wallet_core *core) {
    if (!s) return;
    bwt_hd_clear();
    wipe(s,sizeof *s); s->core=core; s->phase=BW_SESSION_EMPTY;
}
void bw_session_tick(bw_wallet_session *s,uint32_t now,bool boundary_ok) {
    if (!s || !s->core) return;
    if (!boundary_ok) bw_wallet_boundary_failure(s->core);
    (void)bw_wallet_tick(s->core,now);
    if (s->core->state!=BW_WALLET_READY) s->export_pending=false;
    if (s->core->state==BW_WALLET_BLOCKED) {
        clear_wallet(s); wipe(&s->firmware,sizeof s->firmware);
        s->firmware_valid=false;
    } else if (s->core->state!=BW_WALLET_READY) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        /* Persistence owns any bounded unlock quarantine separately. Neither
         * completed backups nor hidden-wallet setup survive a session lock. */
        clear_wallet(s);
#else
        if(s->public_only)clear_wallet(s);
        else if(s->bip39_passphrase_required && s->backup_checked) {
            bwt_hd_clear();
            wipe(s->bip39_passphrase,sizeof s->bip39_passphrase);
            s->bip39_passphrase_len=0;
            wipe(&s->public_data,sizeof s->public_data);
            wipe(s->mnemonic,sizeof s->mnemonic);
            s->has_wallet=false;s->export_pending=false;
            s->phase=BW_SESSION_PASSPHRASE_REQUIRED;
        } else if(!s->has_wallet || !s->backup_checked)clear_wallet(s);
#endif
    }
}
void bw_session_poweroff(bw_wallet_session *s) {
    if (!s) return;
    clear_wallet(s); wipe(&s->firmware,sizeof s->firmware);
    s->firmware_valid=false;
}
void bw_session_cancel(bw_wallet_session *s) {
    if (!s) return;
    s->export_pending=false;
    if (!s->backup_checked) clear_wallet(s);
    else if(s->bip39_passphrase_required && !s->has_wallet) {
        s->export_pending=false;
        s->phase=BW_SESSION_PASSPHRASE_REQUIRED;
    }
    else {
        if(!s->bip39_passphrase_required) {
            wipe(s->recovery,sizeof s->recovery);
            s->recovery_step=0;
        }
        s->phase=BW_SESSION_WALLET_READY;
    }
}
static bool metadata_ready(const bw_wallet_session *s) {
    return ready(s) && s->has_wallet && s->backup_checked &&
        s->phase==BW_SESSION_WALLET_READY;
}
static bool metadata_valid(const char *text,size_t len) {
    size_t i=0,glyphs=0;
    if(!text || len==0 || len>=BW_SESSION_NAME_BYTES ||
       text[0]==' ' || text[len-1]==' ')return false;
    while(i<len) {
        unsigned char ch=(unsigned char)text[i++];
        if(++glyphs>BW_SESSION_NAME_GLYPHS)return false;
        if((ch>='A' && ch<='Z') || (ch>='a' && ch<='z') ||
           (ch>='0' && ch<='9') || ch==' ' || ch=='-' || ch=='_' || ch=='.')
            continue;
        if(ch!=0xc3u || i>=len)return false;
        ch=(unsigned char)text[i++];
        if(ch!=0x84u && ch!=0x96u && ch!=0x9cu && ch!=0xa4u &&
           ch!=0xb6u && ch!=0xbcu && ch!=0x9fu)return false;
    }
    return true;
}
static bw_session_result set_metadata(bw_wallet_session *s,char *dest,
        const char *text,size_t len,uint32_t now) {
    char copy[BW_SESSION_NAME_BYTES]={0};
    if(!metadata_ready(s))return BW_SESSION_DENIED;
    if(!metadata_valid(text,len))return BW_SESSION_INPUT;
    /* Stage first so even a local alias of the old field is handled safely. */
    memcpy(copy,text,len);
    wipe(dest,BW_SESSION_NAME_BYTES);
    memcpy(dest,copy,len);
    wipe(copy,sizeof copy);
    activity(s,now);
    return BW_SESSION_OK;
}
bw_session_result bw_session_local_set_name(bw_wallet_session *s,
        const char *name,size_t len,uint32_t now) {
    if(!s)return BW_SESSION_DENIED;
    return set_metadata(s,s->wallet_name,name,len,now);
}
bw_session_result bw_session_local_set_recognition(bw_wallet_session *s,
        const char *word,size_t len,uint32_t now) {
    if(!s)return BW_SESSION_DENIED;
    return set_metadata(s,s->recognition_word,word,len,now);
}
static bool get_metadata(bw_wallet_session *s,const char *text,
        char *out,size_t capacity) {
    size_t len=0;
    if(out)wipe(out,capacity);
    if(!metadata_ready(s) || !text || !out)return false;
    while(len<BW_SESSION_NAME_BYTES && text[len])len++;
    if(!metadata_valid(text,len) || capacity<=len)return false;
    memcpy(out,text,len+1);
    return true;
}
bool bw_session_name(bw_wallet_session *s,char *out,size_t capacity) {
    return get_metadata(s,s?s->wallet_name:0,out,capacity);
}
bool bw_session_recognition(bw_wallet_session *s,char *out,size_t capacity) {
    return get_metadata(s,s?s->recognition_word:0,out,capacity);
}
bw_session_result bw_session_local_delete_wallet(bw_wallet_session *s,uint32_t now) {
    if(!metadata_ready(s))return BW_SESSION_DENIED;
    clear_wallet(s);
    activity(s,now);
    return BW_SESSION_OK;
}
static bw_session_result finish_entropy(bw_wallet_session *s,uint32_t now) {
    if (!bwt_bip39_from_entropy(s->entropy,32,s->mnemonic,sizeof s->mnemonic) ||
        !bwt_hd_open_entropy(s->entropy,32,&s->public_data)) {
        clear_wallet(s); return BW_SESSION_FAILED;
    }
    s->has_wallet=true; s->backup_checked=false;
    s->seen_pages=0; s->challenge_step=0;
    s->challenge_positions[0]=2; s->challenge_positions[1]=11;
    s->challenge_positions[2]=23;
    s->phase=BW_SESSION_WORDS_SHOW;
    activity(s,now);
    return BW_SESSION_OK;
}
static bw_session_result begin_no_wallet(bw_wallet_session *s,
        bw_session_source source,uint32_t now) {
    bw_entropy_diag diag;
    bw_entropy_result er;
    uint8_t mix[32];
    if (source==BW_SESSION_SOURCE_RECOVERY) {
        s->phase=BW_SESSION_RECOVERY; s->recovery_step=0;
        wipe(s->recovery,sizeof s->recovery); activity(s,now);
        return BW_SESSION_OK;
    }
    if (source==BW_SESSION_SOURCE_DICE || source==BW_SESSION_SOURCE_DICE_MIX) {
        wipe(&s->entropy_report,sizeof s->entropy_report);
        s->generated_dice_count=0;
        s->pending_source=source;
        bw_entropy_dice_init(&s->dice); s->phase=BW_SESSION_DICE;
        activity(s,now); return BW_SESSION_OK;
    }
    if (source!=BW_SESSION_SOURCE_HW) return BW_SESSION_INPUT;
    s->pending_source=source; s->generated_dice_count=0;
    er=bw_entropy_rp2350_collect(s->entropy,&diag);
    s->entropy_report=diag;
    if (er!=BW_ENTROPY_OK) { clear_wallet(s); return BW_SESSION_FAILED; }
    wipe(mix,sizeof mix);
    return finish_entropy(s,now);
}
bw_session_result bw_session_local_new(bw_wallet_session *s,
        bw_session_source source,uint32_t now) {
    if (!private_ready(s)) return BW_SESSION_DENIED;
    if(s->bip39_passphrase_required && !s->has_wallet)
        return BW_SESSION_DENIED;
    if (source>BW_SESSION_SOURCE_DICE_MIX) return BW_SESSION_INPUT;
    if (s->has_wallet) {
        s->export_pending=false;
        s->pending_source=source; s->phase=BW_SESSION_REPLACE_CONFIRM;
        activity(s,now); return BW_SESSION_NEEDS_DELETE;
    }
    clear_wallet(s);
    return begin_no_wallet(s,source,now);
}
bw_session_result bw_session_local_replace_confirm(bw_wallet_session *s,
        uint32_t now) {
    bw_session_source source;
    if (!private_ready(s) || s->phase!=BW_SESSION_REPLACE_CONFIRM || !s->has_wallet)
        return BW_SESSION_DENIED;
    source=s->pending_source; clear_wallet(s);
    return begin_no_wallet(s,source,now);
}
bw_session_result bw_session_local_dice_add(bw_wallet_session *s,
        uint8_t face,uint32_t now) {
    if (!private_ready(s) || s->phase!=BW_SESSION_DICE) return BW_SESSION_DENIED;
    if (bw_entropy_dice_add(&s->dice,face)!=BW_ENTROPY_OK)
        return BW_SESSION_INPUT;
    activity(s,now); return BW_SESSION_OK;
}
bw_session_result bw_session_local_dice_finish(bw_wallet_session *s,
        uint32_t now) {
    uint8_t mix[32]; bw_entropy_diag diag; bw_entropy_result er;
    if (!private_ready(s) || s->phase!=BW_SESSION_DICE) return BW_SESSION_DENIED;
    if (s->dice.count<BW_ENTROPY_DICE_MIN) return BW_SESSION_INCOMPLETE;
    s->generated_dice_count=s->dice.count;
    if (s->pending_source==BW_SESSION_SOURCE_DICE_MIX) {
        er=bw_entropy_rp2350_collect(mix,&diag);
        s->entropy_report=diag;
        if (er!=BW_ENTROPY_OK) {
            wipe(mix,sizeof mix); clear_wallet(s); return BW_SESSION_FAILED;
        }
        er=bw_entropy_dice_finalize(&s->dice,mix,sizeof mix,s->entropy);
        wipe(mix,sizeof mix);
    } else er=bw_entropy_dice_finalize(&s->dice,0,0,s->entropy);
    if (er!=BW_ENTROPY_OK) { clear_wallet(s); return BW_SESSION_FAILED; }
    return finish_entropy(s,now);
}
uint16_t bw_session_dice_count(const bw_wallet_session *s) {
    return s && s->phase==BW_SESSION_DICE ? s->dice.count : 0;
}
void bw_session_local_page_presented(bw_wallet_session *s,uint8_t page,
        uint32_t now) {
    if (!private_ready(s) || s->phase!=BW_SESSION_WORDS_SHOW || page>=6) return;
    s->seen_pages |= (uint32_t)1u<<page;
    (void)now;
}
bw_session_result bw_session_local_backup_begin(bw_wallet_session *s,
        uint32_t now) {
    if (!private_ready(s) || s->phase!=BW_SESSION_WORDS_SHOW) return BW_SESSION_DENIED;
    if (s->seen_pages!=0x3fu) return BW_SESSION_INCOMPLETE;
    s->phase=BW_SESSION_BACKUP_CHECK; s->challenge_step=0;
    activity(s,now); return BW_SESSION_OK;
}
uint8_t bw_session_challenge_index(const bw_wallet_session *s) {
    return s && s->phase==BW_SESSION_BACKUP_CHECK &&
        s->challenge_step<BW_SESSION_CHALLENGES ?
        s->challenge_positions[s->challenge_step] : 0xffu;
}
static bool prefix_word(const char *prefix,size_t len,const char **word) {
    const char *p; size_t n,i;
    if (!prefix || !word || len<3 || len>4) return false;
    for (i=0;i<len;i++) if (prefix[i]<'a'||prefix[i]>'z') return false;
    p=mnemonic_complete_word(prefix,len);
    if (!p) return false;
    n=strlen(p);
    if (len==3 && n!=3) return false;
    *word=p; return true;
}
static const char *word_at(const char *mnemonic,unsigned index) {
    const char *p=mnemonic; unsigned i=0;
    while (*p && i<index) { if (*p==' ') i++; p++; }
    return i==index && *p ? p : 0;
}
static bool matches_word(const char *at,const char *word) {
    size_t n=strlen(word);
    return at && strncmp(at,word,n)==0 &&
        (at[n]==' ' || at[n]=='\0');
}
bw_session_result bw_session_local_backup_answer(bw_wallet_session *s,
        const char *prefix,size_t len,uint32_t now) {
    const char *word,*at;
    if (!private_ready(s) || s->phase!=BW_SESSION_BACKUP_CHECK) return BW_SESSION_DENIED;
    if (!prefix_word(prefix,len,&word)) return BW_SESSION_INPUT;
    at=word_at(s->mnemonic,bw_session_challenge_index(s));
    if (!matches_word(at,word)) {
        s->challenge_step=0; return BW_SESSION_FAILED;
    }
    s->challenge_step++;
    if (s->challenge_step==BW_SESSION_CHALLENGES) {
        s->backup_checked=true; s->phase=BW_SESSION_WALLET_READY;
    }
    activity(s,now); return BW_SESSION_OK;
}
bw_session_result bw_session_local_recovery_begin(bw_wallet_session *s,
        uint32_t now) {
    if (!private_ready(s)) return BW_SESSION_DENIED;
    if(s->bip39_passphrase_required && !s->has_wallet)
        return BW_SESSION_DENIED;
    if (s->has_wallet) {
        s->export_pending=false;
        s->pending_source=BW_SESSION_SOURCE_RECOVERY;
        s->phase=BW_SESSION_REPLACE_CONFIRM; activity(s,now);
        return BW_SESSION_NEEDS_DELETE;
    }
    clear_wallet(s);
    return begin_no_wallet(s,BW_SESSION_SOURCE_RECOVERY,now);
}
bw_session_result bw_session_local_recovery_word(bw_wallet_session *s,
        const char *prefix,size_t len,uint32_t now) {
    const char *word; size_t used,n,entropy_len=0;
    if (!private_ready(s) || s->phase!=BW_SESSION_RECOVERY) return BW_SESSION_DENIED;
    if (!prefix_word(prefix,len,&word)) return BW_SESSION_INPUT;
    used=strlen(s->recovery); n=strlen(word);
    if (used+n+2>sizeof s->recovery) return BW_SESSION_FAILED;
    if (used) s->recovery[used++]=' ';
    memcpy(s->recovery+used,word,n+1);
    s->recovery_step++; activity(s,now);
    if (s->recovery_step<24) return BW_SESSION_OK;
    if (!bwt_bip39_recover(s->recovery,strlen(s->recovery),s->entropy,
            sizeof s->entropy,&entropy_len) || entropy_len!=32) {
        clear_wallet(s); return BW_SESSION_FAILED;
    }
    memcpy(s->mnemonic,s->recovery,strlen(s->recovery)+1);
    wipe(s->recovery,sizeof s->recovery);
    s->phase=BW_SESSION_RECOVERY_PASSPHRASE_CHOICE;
    return BW_SESSION_OK;
}
bw_session_result bw_session_local_recovery_finish(bw_wallet_session *s,
        const char *passphrase,size_t length,uint32_t now) {
    char copy[128];
    if(!private_ready(s)||s->phase!=BW_SESSION_RECOVERY_PASSPHRASE_CHOICE)
        return BW_SESSION_DENIED;
    if(!passphrase && length)return BW_SESSION_INPUT;
    if(!passphrase)passphrase="";
    if(!bwt_hd_passphrase_valid(passphrase,length))return BW_SESSION_INPUT;
    if(length)memcpy(copy,passphrase,length);
    if(!bwt_hd_open_entropy_passphrase(s->entropy,sizeof s->entropy,
            length?copy:passphrase,length,&s->public_data)) {
        wipe(copy,sizeof copy);
        clear_wallet(s);return BW_SESSION_FAILED;
    }
    wipe(s->bip39_passphrase,sizeof s->bip39_passphrase);
    if(length)memcpy(s->bip39_passphrase,copy,length);
    wipe(copy,sizeof copy);
    s->bip39_passphrase_len=(uint8_t)length;
    s->bip39_passphrase_required=length!=0;
    s->has_wallet=true;s->backup_checked=true;
    s->phase=BW_SESSION_WALLET_READY;activity(s,now);return BW_SESSION_OK;
}
bool bw_session_local_set_passphrase_storage(bw_wallet_session *s,bool store,uint32_t now) {
    if(!private_ready(s) || !s->has_wallet || !s->backup_checked ||
       s->phase!=BW_SESSION_WALLET_READY)return false;
    if(store && (!s->bip39_passphrase_required || !s->bip39_passphrase_len ||
       !bwt_hd_passphrase_valid(s->bip39_passphrase,s->bip39_passphrase_len)))return false;
    s->bip39_passphrase_stored=store;activity(s,now);return true;
}
bw_session_result bw_session_local_passphrase_unlock(bw_wallet_session *s,
        const char *passphrase,size_t length,uint32_t now) {
    char copy[128];
    if(!private_ready(s)||s->phase!=BW_SESSION_PASSPHRASE_REQUIRED||
       !s->backup_checked||!s->bip39_passphrase_required||s->has_wallet)
        return BW_SESSION_DENIED;
    if(!length||!bwt_hd_passphrase_valid(passphrase,length))return BW_SESSION_INPUT;
    memcpy(copy,passphrase,length);
    wipe(&s->public_data,sizeof s->public_data);
    if(!bwt_hd_open_entropy_passphrase(s->entropy,sizeof s->entropy,
            copy,length,&s->public_data)) {
        wipe(copy,sizeof copy);bwt_hd_clear();
        wipe(&s->public_data,sizeof s->public_data);
        return BW_SESSION_FAILED;
    }
    wipe(s->bip39_passphrase,sizeof s->bip39_passphrase);
    memcpy(s->bip39_passphrase,copy,length);
    wipe(copy,sizeof copy);
    s->bip39_passphrase_len=(uint8_t)length;
    s->has_wallet=true;s->phase=BW_SESSION_WALLET_READY;
    activity(s,now);return BW_SESSION_OK;
}
bool bw_session_word(const bw_wallet_session *s,unsigned index,
        char *out,size_t capacity) {
    const char *p; size_t n=0;
    if (out) wipe(out,capacity);
    if (!private_ready(s) || !s->has_wallet || s->phase!=BW_SESSION_WORDS_SHOW ||
        index>=24 || !out) return false;
    p=word_at(s->mnemonic,index); if (!p) return false;
    while (p[n] && p[n]!=' ') n++;
    if (n+1>capacity) return false;
    memcpy(out,p,n); out[n]=0; return true;
}
bool bw_session_public(const bw_wallet_session *s,bwt_hd_public *out) {
    if (!ready(s) || !s->has_wallet || !s->backup_checked ||
        s->phase!=BW_SESSION_WALLET_READY || !out) {
        if(out)wipe(out,sizeof *out);
        return false;
    }
    *out=s->public_data; return true;
}
bool bw_session_address(const bw_wallet_session *s,unsigned branch,
        uint32_t index,char *out,size_t capacity) {
    if (!ready(s) || !s->has_wallet || !s->backup_checked ||
        s->phase!=BW_SESSION_WALLET_READY || !out ||
        branch>1 || index>BWT_HD_MAX_INDEX) {
        if(out)wipe(out,capacity);
        return false;
    }
    return bwt_hd_address(branch,index,out,capacity);
}
bw_session_result bw_session_local_firmware_check(bw_wallet_session *s,
        uint32_t now) {
    if (!ready(s)) return BW_SESSION_DENIED;
    wipe(&s->firmware,sizeof s->firmware); s->firmware_valid=false;
    if (!bw_firmware_check_run(&s->firmware)) {
        bw_wallet_boundary_failure(s->core);
        clear_wallet(s);
        return BW_SESSION_BOUNDARY;
    }
    s->firmware_valid=true; activity(s,now); return BW_SESSION_OK;
}
bool bw_session_firmware(const bw_wallet_session *s,bw_fw_report *out) {
    if (!ready(s) || !s->firmware_valid || !out) {
        if(out)wipe(out,sizeof *out);
        return false;
    }
    *out=s->firmware; return true;
}
static bool append_public(char *out,size_t capacity,size_t *used,
        const char *text,size_t bound) {
    size_t n=0;
    while(n<bound && text[n]) {
        unsigned char ch=(unsigned char)text[n];
        if(ch!=10u && (ch<32u || ch>126u)) return false;
        n++;
    }
    if(n==bound || *used>=capacity || n>=capacity-*used) return false;
    memcpy(out+*used,text,n); *used+=n; out[*used]=0;
    return true;
}
bw_session_result bw_session_local_export_confirm(bw_wallet_session *s,uint32_t now) {
    if(!ready(s) || !s->has_wallet || !s->backup_checked ||
       s->phase!=BW_SESSION_WALLET_READY) return BW_SESSION_DENIED;
    s->export_pending=true; activity(s,now); return BW_SESSION_OK;
}
bool bw_session_take_export(bw_wallet_session *s,char *out,size_t capacity,size_t *length) {
    size_t used=0;
    if(out) wipe(out,capacity);
    if(length) *length=0;
    if(!s) return false;
    bool ticket=s->export_pending;
    s->export_pending=false;
    if(!ticket || !out || !length || capacity>BW_SESSION_EXPORT_CAPACITY ||
       !ready(s) || !s->has_wallet || !s->backup_checked ||
       s->phase!=BW_SESSION_WALLET_READY) return false;
#define APPEND(v,b) do { if(!append_public(out,capacity,&used,(v),(b))) goto fail; } while(0)
    APPEND("BWT-PUB-2\nFPR=",sizeof "BWT-PUB-2\nFPR=");
    APPEND(s->public_data.master_fingerprint,sizeof s->public_data.master_fingerprint);
    APPEND("\nXPUB=",sizeof "\nXPUB=");
    APPEND(s->public_data.account_tpub,sizeof s->public_data.account_tpub);
    APPEND("\nRECEIVE=",sizeof "\nRECEIVE=");
    APPEND(s->public_data.receive_descriptor,sizeof s->public_data.receive_descriptor);
    APPEND("\nCHANGE=",sizeof "\nCHANGE=");
    APPEND(s->public_data.change_descriptor,sizeof s->public_data.change_descriptor);
    APPEND("\nEND\n",sizeof "\nEND\n");
#undef APPEND
    *length=used; return true;
fail:
    wipe(out,capacity); return false;
}
