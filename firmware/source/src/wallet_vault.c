#include "wallet_vault.h"
#include "../vendor/trezor-crypto/memzero.h"
#include "../vendor/trezor-crypto/consteq.h"
#include "../vendor/trezor-crypto/chacha20poly1305/rfc7539.h"
#include <string.h>
#include <limits.h>

#if !defined(BWT_TEST_ONLY) || !BWT_TEST_ONLY
#error "DEV testnet vault requires BWT_TEST_ONLY"
#endif
#define HEADER 64u
#define PLAIN_V1 112u
#define PLAIN_V2 (PLAIN_V1+1u+BW_VAULT_BIP39_MAX)
#define PAGE 256u
#define COMMIT_V1 256u
#define COMMIT_V2 512u
_Static_assert(HEADER+PLAIN_V2+16u<=COMMIT_V2,"Stored phrase must fit before commit");
enum { OP_OPEN=1, OP_SAVE, OP_DELETE };
enum { ST_IDLE=0, ST_KDF, ST_AUTH, ST_ENCRYPT, ST_ERASE,
       ST_BODY, ST_READ_BODY, ST_BODY_SECOND, ST_READ_BODY_SECOND, ST_COMMIT, ST_READ_COMMIT, ST_ERASE_OLD, ST_DONE };
static const uint8_t magic[7]={'B','W','T','V','L','T','0'};
static const uint8_t commit[8]={'C','O','M','M','I','T','0','1'};

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void put32(uint8_t *p,uint32_t n) {
    for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(n>>(8u*i));
}
static uint64_t get64(const uint8_t *p) {
    return (uint64_t)get32(p)|((uint64_t)get32(p+4)<<32);
}
static void put64(uint8_t *p,uint64_t n) {put32(p,(uint32_t)n);put32(p+4,(uint32_t)(n>>32));}
static bool filled(const uint8_t *p,size_t n,uint8_t value) {
    uint8_t diff=0;for(size_t i=0;i<n;i++)diff|=(uint8_t)(p[i]^value);return diff==0;
}
static bool format2(const uint8_t *r) {return r[7]=='2';}
static size_t record_size(const uint8_t *r) {return format2(r)?BW_VAULT_MAX_RECORD_BYTES:BW_VAULT_RECORD_BYTES;}
static size_t plain_size(const uint8_t *r) {return format2(r)?PLAIN_V2:PLAIN_V1;}
static size_t commit_offset(const uint8_t *r) {return format2(r)?COMMIT_V2:COMMIT_V1;}
static bool record_valid(const uint8_t *r) {
    size_t plain=plain_size(r),tag=HEADER+plain,marker=commit_offset(r);
    return !memcmp(r,magic,7) && (r[7]=='1'||r[7]=='2') &&
        get32(r+8)==(format2(r)?0x00400002u:0x00400001u) &&
        get32(r+12)==record_size(r) && get64(r+16)!=0 &&
        get32(r+24)==BW_VAULT_ITERATIONS && get32(r+28)<=1u &&
        get32(r+60)==plain && filled(r+tag+16u,marker-tag-16u,0xff) &&
        !memcmp(r+marker,commit,8) && filled(r+marker+8u,record_size(r)-marker-8u,0xff);
}
static bool text_valid(const char *p) {
    size_t len=0,i=0,glyph=0;
    while(len<33 && p[len])len++;
    if(len==33 || (len && (p[0]==' ' || p[len-1]==' ')))return false;
    while(i<len) {
        unsigned char c=(unsigned char)p[i++];
        if(++glyph>16)return false;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_'||c=='.')continue;
        if(c!=0xc3 || i>=len)return false;
        c=(unsigned char)p[i++];
        if(c!=0x84&&c!=0x96&&c!=0x9c&&c!=0xa4&&c!=0xb6&&c!=0xbc&&c!=0x9f)return false;
    }
    return true;
}
static bool payload_valid(const bw_vault_payload *p) {
    if(!p || !text_valid(p->wallet_name)||!text_valid(p->recognition_word)||p->pin_length<6||p->pin_length>12)return false;
    for(unsigned i=0;i<p->pin_length;i++)if(p->pin[i]<'0'||p->pin[i]>'9')return false;
    if(p->bip39_passphrase_stored) {
        if(!p->bip39_passphrase_required || !p->bip39_passphrase_length ||
           p->bip39_passphrase_length>BW_VAULT_BIP39_MAX)return false;
        for(unsigned i=0;i<p->bip39_passphrase_length;i++)
            if((unsigned char)p->bip39_passphrase[i]<32 || (unsigned char)p->bip39_passphrase[i]>126)return false;
    } else if(p->bip39_passphrase_length)return false;
    for(unsigned i=p->bip39_passphrase_length;i<BW_VAULT_BIP39_MAX;i++)
        if(p->bip39_passphrase[i])return false;
    return true;
}
bool bw_vault_password_valid(const char *p,size_t n) {
    if(!p||n<BW_VAULT_PASSPHRASE_MIN||n>BW_VAULT_PASSPHRASE_MAX||p[0]==' '||p[n-1]==' ')return false;
    for(size_t i=0;i<n;i++)if((unsigned char)p[i]<32||(unsigned char)p[i]>126)return false;
    return true;
}
static void encode(const bw_vault_payload *p,uint8_t out[PLAIN_V2]) {
    memzero(out,PLAIN_V2);out[0]=p->bip39_passphrase_stored?3:p->bip39_passphrase_required?2:1;
    memcpy(out+1,p->entropy,32);
    memcpy(out+33,p->wallet_name,strlen(p->wallet_name));
    memcpy(out+66,p->recognition_word,strlen(p->recognition_word));
    out[99]=p->pin_length;memcpy(out+100,p->pin,p->pin_length);
    if(p->bip39_passphrase_stored) {
        out[112]=p->bip39_passphrase_length;
        memcpy(out+113,p->bip39_passphrase,p->bip39_passphrase_length);
    }
}
static bool decode(const uint8_t in[PLAIN_V2],bool stored_format,bw_vault_payload *p) {
    memzero(p,sizeof *p);
    if(stored_format?in[0]!=3:(in[0]!=1 && in[0]!=2))return false;
    p->bip39_passphrase_required=in[0]!=1;
    p->bip39_passphrase_stored=stored_format;
    if(stored_format) {
        p->bip39_passphrase_length=in[112];
        memcpy(p->bip39_passphrase,in+113,BW_VAULT_BIP39_MAX);
    }
    memcpy(p->entropy,in+1,32);memcpy(p->wallet_name,in+33,33);
    memcpy(p->recognition_word,in+66,33);p->pin_length=in[99];memcpy(p->pin,in+100,12);
    if(!payload_valid(p)){memzero(p,sizeof *p);return false;}
    return true;
}
static bw_vault_result fail(bw_vault *v,bw_vault_result result) {
    memzero(v->key,sizeof v->key);memzero(&v->kdf,sizeof v->kdf);
    memzero(&v->payload,sizeof v->payload);memzero(v->work,sizeof v->work);
    v->key_valid=false;v->payload_available=false;v->remaining=0;v->stage=ST_IDLE;
    if(result!=BW_VAULT_AUTH)v->initialized=false;
    v->result=result;return result;
}
void bw_vault_clear(bw_vault *v) {if(v)memzero(v,sizeof *v);}

bw_vault_result bw_vault_init(bw_vault *v,const bw_vault_io *io) {
    if(!v)return BW_VAULT_INPUT;
    if(!io||!io->read||!io->erase||!io->program||!io->random){
        bw_vault_clear(v);v->result=BW_VAULT_INPUT;return BW_VAULT_INPUT;
    }
    bw_vault_io copy=*io;bw_vault_clear(v);v->io=copy;
    if(!v->io.read(v->io.context,0,0,v->record,BW_VAULT_RECORD_BYTES)||
       !v->io.read(v->io.context,1,0,v->work,BW_VAULT_RECORD_BYTES))return fail(v,BW_VAULT_IO);
    if((format2(v->record) && !v->io.read(v->io.context,0,512,v->record+512,256)) ||
       (format2(v->work) && !v->io.read(v->io.context,1,512,v->work+512,256)))return fail(v,BW_VAULT_IO);
    bool empty0=filled(v->record,BW_VAULT_RECORD_BYTES,0xff),empty1=filled(v->work,BW_VAULT_RECORD_BYTES,0xff);
    if((!empty0&&!record_valid(v->record))||(!empty1&&!record_valid(v->work)))return fail(v,BW_VAULT_CORRUPT);
    v->initialized=true;
    if(empty0&&empty1){memzero(v->work,sizeof v->work);v->result=BW_VAULT_EMPTY;return v->result;}
    uint64_t a=empty0?0:get64(v->record+16),b=empty1?0:get64(v->work+16);
    if(a==b)return fail(v,BW_VAULT_CORRUPT);
    if(b>a){memcpy(v->record,v->work,sizeof v->record);v->active_slot=1;}
    v->sequence=get64(v->record+16);v->have_record=true;
    memzero(v->work,sizeof v->work);v->result=BW_VAULT_LOCKED;return v->result;
}
static void kdf_start(bw_vault *v,const char *pass,size_t len,const uint8_t salt[16]) {
    uint8_t input[32];memcpy(input,"BWT-DEV-VAULT-v1",16);memcpy(input+16,salt,16);
    pbkdf2_hmac_sha256_Init(&v->kdf,(const uint8_t *)pass,len,input,sizeof input,1);
    memzero(input,sizeof input);v->remaining=BW_VAULT_ITERATIONS;
    v->stage=ST_KDF;v->result=BW_VAULT_BUSY;
}
static bw_vault_result new_record(bw_vault *v,bool first,bool deleted) {
    uint8_t random[28]={0};
    if(v->sequence==UINT64_MAX)return fail(v,BW_VAULT_DENIED);
    if(!v->io.random(v->io.context,random,first?28u:12u)){
        memzero(random,sizeof random);return fail(v,BW_VAULT_RNG);
    }
    const uint8_t *nonce=first?random+16:random;
    if(filled(nonce,12,0)||(v->have_record&&consteq(nonce,v->record+48,12))){
        memzero(random,sizeof random);return fail(v,BW_VAULT_RNG);
    }
    bool stored_format=deleted?format2(v->record):v->payload.bip39_passphrase_stored;
    memzero(v->work,sizeof v->work);
    memset(v->work,0xff,stored_format?BW_VAULT_MAX_RECORD_BYTES:BW_VAULT_RECORD_BYTES);
    memcpy(v->work,magic,7);v->work[7]=stored_format?'2':'1';
    put32(v->work+8,stored_format?0x00400002u:0x00400001u);
    put32(v->work+12,stored_format?BW_VAULT_MAX_RECORD_BYTES:BW_VAULT_RECORD_BYTES);
    put64(v->work+16,v->sequence+1);put32(v->work+24,BW_VAULT_ITERATIONS);
    put32(v->work+28,deleted?1u:0u);
    memcpy(v->work+32,first?random:v->record+32,16);memcpy(v->work+48,nonce,12);
    put32(v->work+60,(uint32_t)plain_size(v->work));memzero(random,sizeof random);
    v->target_slot=v->have_record?(v->active_slot^1u):0;
    v->operation=deleted?OP_DELETE:OP_SAVE;v->stage=ST_ENCRYPT;
    v->result=BW_VAULT_BUSY;v->payload_available=false;return v->result;
}
bw_vault_result bw_vault_start_create(bw_vault *v,const bw_vault_payload *p,const char *pass,size_t len) {
    if(!v||!v->initialized||!((v->result==BW_VAULT_EMPTY&&!v->have_record)||v->result==BW_VAULT_DELETED))return BW_VAULT_DENIED;
    if(!payload_valid(p)||!bw_vault_password_valid(pass,len))return BW_VAULT_INPUT;
    v->payload=*p;
    if(new_record(v,true,false)!=BW_VAULT_BUSY)return v->result;
    kdf_start(v,pass,len,v->work+32);return v->result;
}
bw_vault_result bw_vault_start_open(bw_vault *v,const char *pass,size_t len) {
    if(!v||!v->initialized||!v->have_record||v->result==BW_VAULT_BUSY)return BW_VAULT_DENIED;
    if(!bw_vault_password_valid(pass,len))return BW_VAULT_INPUT;
    memzero(v->key,sizeof v->key);memzero(&v->payload,sizeof v->payload);
    v->key_valid=false;v->payload_available=false;v->operation=OP_OPEN;
    kdf_start(v,pass,len,v->record+32);return v->result;
}
bw_vault_result bw_vault_start_update(bw_vault *v,const bw_vault_payload *p) {
    if(!v||!v->initialized||!v->key_valid||!v->have_record||v->result!=BW_VAULT_OK)return BW_VAULT_DENIED;
    if(!payload_valid(p))return BW_VAULT_INPUT;
    v->payload=*p;return new_record(v,false,false);
}
bw_vault_result bw_vault_start_delete(bw_vault *v) {
    if(!v||!v->initialized||!v->key_valid||!v->have_record||v->result!=BW_VAULT_OK)return BW_VAULT_DENIED;
    memzero(&v->payload,sizeof v->payload);return new_record(v,false,true);
}
bw_vault_result bw_vault_start_metadata_update(bw_vault *v,
    const char name[33],const char recognition[33]) {
    if(!v||!v->initialized||!v->key_valid||!v->have_record||
       v->result!=BW_VAULT_OK||!v->payload_available)return BW_VAULT_DENIED;
    if((!name&&!recognition)||(name&&recognition)||
       (name&&!text_valid(name))||(recognition&&!text_valid(recognition)))return BW_VAULT_INPUT;
    char *target=name?v->payload.wallet_name:v->payload.recognition_word;
    const char *source=name?name:recognition;
    memzero(target,33);memcpy(target,source,strlen(source));
    return new_record(v,false,false);
}
/* Authenticate ciphertext before decryption. No unauthenticated plaintext leaves
 * this function. Caller-owned key/context and plaintext are always wiped. */
static bool decrypt(const uint8_t record[BW_VAULT_MAX_RECORD_BYTES],const uint8_t key[32],uint8_t plain[PLAIN_V2]) {
    chacha20poly1305_ctx ctx;uint8_t tag[16];bool ok;
    size_t plain_bytes=plain_size(record);
    memzero(plain,PLAIN_V2);
    rfc7539_init(&ctx,key,record+48);rfc7539_auth(&ctx,record,HEADER);
    poly1305_update(&ctx.poly1305,record+HEADER,plain_bytes);
    rfc7539_finish(&ctx,HEADER,(int64_t)plain_bytes,tag);ok=consteq(tag,record+HEADER+plain_bytes,16);
    if(ok)ECRYPT_encrypt_bytes(&ctx.chacha20,record+HEADER,plain,(uint32_t)plain_bytes);
    memzero(tag,sizeof tag);memzero(&ctx,sizeof ctx);return ok;
}
static void encrypt(bw_vault *v) {
    uint8_t plain[PLAIN_V2];chacha20poly1305_ctx ctx;
    size_t plain_bytes=plain_size(v->work);
    if(v->operation==OP_DELETE)memzero(plain,sizeof plain);else encode(&v->payload,plain);
    rfc7539_init(&ctx,v->key,v->work+48);rfc7539_auth(&ctx,v->work,HEADER);
    ECRYPT_encrypt_bytes(&ctx.chacha20,plain,v->work+HEADER,(uint32_t)plain_bytes);
    poly1305_update(&ctx.poly1305,v->work+HEADER,plain_bytes);
    rfc7539_finish(&ctx,HEADER,(int64_t)plain_bytes,v->work+HEADER+plain_bytes);
    memzero(plain,sizeof plain);memzero(&ctx,sizeof ctx);memzero(&v->payload,sizeof v->payload);
}
bw_vault_result bw_vault_step(bw_vault *v) {
    if(!v||!v->initialized)return BW_VAULT_DENIED;
    if(v->result!=BW_VAULT_BUSY)return v->result;
    switch(v->stage) {
    case ST_KDF: {
        uint32_t count=v->remaining>BW_VAULT_KDF_STEP?BW_VAULT_KDF_STEP:v->remaining;
        pbkdf2_hmac_sha256_Update(&v->kdf,count);v->remaining-=count;
        if(!v->remaining){pbkdf2_hmac_sha256_Final(&v->kdf,v->key);v->stage=v->operation==OP_OPEN?ST_AUTH:ST_ENCRYPT;}
        break;
    }
    case ST_AUTH: {
        uint8_t plain[PLAIN_V2];bool ok=decrypt(v->record,v->key,plain);
        if(!ok){memzero(plain,sizeof plain);return fail(v,BW_VAULT_AUTH);}
        if(get32(v->record+28)==1u) {
            bool zero=filled(plain,plain_size(v->record),0);memzero(plain,sizeof plain);
            if(!zero)return fail(v,BW_VAULT_CORRUPT);
            (void)fail(v,BW_VAULT_DELETED);v->initialized=true;return BW_VAULT_DELETED;
        }
        ok=decode(plain,format2(v->record),&v->payload);memzero(plain,sizeof plain);
        if(!ok)return fail(v,BW_VAULT_CORRUPT);
        v->key_valid=true;v->payload_available=true;v->stage=ST_IDLE;v->result=BW_VAULT_OK;break;
    }
    case ST_ENCRYPT:encrypt(v);v->stage=ST_ERASE;break;
    case ST_ERASE:
        if(!v->io.erase(v->io.context,v->target_slot))return fail(v,BW_VAULT_IO);
        v->stage=ST_BODY;break;
    case ST_BODY:
        if(!v->io.program(v->io.context,v->target_slot,0,v->work,256))return fail(v,BW_VAULT_IO);
        v->stage=ST_READ_BODY;break;
    case ST_READ_BODY: {
        uint8_t check[256];bool ok=v->io.read(v->io.context,v->target_slot,0,check,sizeof check)&&consteq(check,v->work,sizeof check);
        memzero(check,sizeof check);if(!ok)return fail(v,BW_VAULT_IO);
        v->stage=format2(v->work)?ST_BODY_SECOND:ST_COMMIT;break;
    }
    case ST_BODY_SECOND:
        if(!v->io.program(v->io.context,v->target_slot,256,v->work+256,256))return fail(v,BW_VAULT_IO);
        v->stage=ST_READ_BODY_SECOND;break;
    case ST_READ_BODY_SECOND: {
        uint8_t check[256];
        bool ok=v->io.read(v->io.context,v->target_slot,256,check,sizeof check) && consteq(check,v->work+256,sizeof check);
        memzero(check,sizeof check);if(!ok)return fail(v,BW_VAULT_IO);
        v->stage=ST_COMMIT;break;
    }
    case ST_COMMIT:
        memcpy(v->work+commit_offset(v->work),commit,sizeof commit);
        if(!v->io.program(v->io.context,v->target_slot,commit_offset(v->work),v->work+commit_offset(v->work),256))return fail(v,BW_VAULT_IO);
        v->stage=ST_READ_COMMIT;break;
    case ST_READ_COMMIT: {
        uint8_t check[BW_VAULT_MAX_RECORD_BYTES]={0},plain[PLAIN_V2];
        bool ok=v->io.read(v->io.context,v->target_slot,0,check,512) &&
            (!format2(v->work) || v->io.read(v->io.context,v->target_slot,512,check+512,256)) &&
            consteq(check,v->work,record_size(v->work)) && record_valid(check) && decrypt(check,v->key,plain);
        memzero(check,sizeof check);memzero(plain,sizeof plain);
        if(!ok)return fail(v,BW_VAULT_IO);
        v->stage=v->have_record?ST_ERASE_OLD:ST_DONE;break;
    }
    case ST_ERASE_OLD:
        if(!v->io.erase(v->io.context,v->active_slot))return fail(v,BW_VAULT_IO);
        v->stage=ST_DONE;break;
    case ST_DONE:
        memcpy(v->record,v->work,sizeof v->record);memzero(v->work,sizeof v->work);
        v->sequence=get64(v->record+16);v->active_slot=v->target_slot;v->have_record=true;
        v->stage=ST_IDLE;v->key_valid=true;v->result=BW_VAULT_OK;
        if(v->operation==OP_DELETE){(void)fail(v,BW_VAULT_DELETED);v->initialized=true;return BW_VAULT_DELETED;}
        break;
    default:return fail(v,BW_VAULT_CORRUPT);
    }
    return v->result;
}
bool bw_vault_take_payload(bw_vault *v,bw_vault_payload *out) {
    if(out)memzero(out,sizeof *out);
    if(!v||!out||!v->initialized||v->result!=BW_VAULT_OK||!v->payload_available)return false;
    *out=v->payload;memzero(&v->payload,sizeof v->payload);v->payload_available=false;return true;
}
