#ifndef BW_WALLET_VAULT_H
#define BW_WALLET_VAULT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "../vendor/trezor-crypto/pbkdf2.h"

/* DEV/testnet only. No hardware root, anti-rollback, or PIN-only at-rest claim.
 * Single trusted Secure caller; never map this context/payload to Nonsecure. */
#define BW_VAULT_SLOT_BYTES 4096u
#define BW_VAULT_RECORD_BYTES 512u /* Legacy V1; never change its disk size. */
#define BW_VAULT_MAX_RECORD_BYTES 768u /* V2: two data pages, separate commit page. */
#define BW_VAULT_PROGRAM_BYTES 256u
#define BW_VAULT_PASSPHRASE_MIN 20u
#define BW_VAULT_PASSPHRASE_MAX 128u
#define BW_VAULT_ITERATIONS 100000u
#define BW_VAULT_KDF_STEP 128u
#define BW_VAULT_BIP39_MAX 128u

typedef struct {
    uint8_t entropy[32];
    char wallet_name[33];
    char recognition_word[33];
    uint8_t pin_length;
    char pin[12];
    bool bip39_passphrase_required; /* Types 1/2 remain legacy-compatible. */
    bool bip39_passphrase_stored; /* Explicit opt-in; authenticated V2 type 3. */
    uint8_t bip39_passphrase_length;
    char bip39_passphrase[BW_VAULT_BIP39_MAX]; /* Secure plaintext scope only. */
} bw_vault_payload;

typedef struct {
    void *context;
    /* Slots are 0/1. Portable core cannot address firmware or OTP.
     * read: <=512 bytes within the first 768 bytes. erase: entire 4KiB slot. program: exactly 256 bytes
     * at offset 0, 256 or 512. Callback success means operation completed.
     * Root adapter owns XIP/IRQ/core1/USB safety and bounded physical time. */
    bool (*read)(void *,unsigned slot,size_t offset,uint8_t *out,size_t length);
    bool (*erase)(void *,unsigned slot);
    bool (*program)(void *,unsigned slot,size_t offset,const uint8_t *data,size_t length);
    bool (*random)(void *,uint8_t *out,size_t length);
} bw_vault_io;

typedef enum {
    BW_VAULT_OK=0, BW_VAULT_BUSY, BW_VAULT_EMPTY, BW_VAULT_LOCKED,
    BW_VAULT_DELETED, BW_VAULT_AUTH, BW_VAULT_INPUT, BW_VAULT_IO,
    BW_VAULT_CORRUPT, BW_VAULT_RNG, BW_VAULT_DENIED
} bw_vault_result;

typedef struct {
    bw_vault_io io;
    PBKDF2_HMAC_SHA256_CTX kdf;
    uint8_t record[BW_VAULT_MAX_RECORD_BYTES];
    uint8_t work[BW_VAULT_MAX_RECORD_BYTES];
    uint8_t key[32];
    bw_vault_payload payload;
    uint32_t remaining;
    uint64_t sequence;
    bw_vault_result result;
    unsigned active_slot,target_slot,stage,operation;
    bool initialized,key_valid,payload_available,have_record;
} bw_vault;

/* Reads both slot headers/records. Any dirty incomplete slot causes CORRUPT;
 * no automatic rollback to an older image after corruption/power loss. */
bw_vault_result bw_vault_init(bw_vault *v,const bw_vault_io *io);
/* Printable ASCII passphrase, explicit length. Length is NOT entropy proof.
 * Calls initialize incremental PBKDF2; caller may wipe input immediately. */
bool bw_vault_password_valid(const char *passphrase,size_t length);
bw_vault_result bw_vault_start_create(bw_vault *v,const bw_vault_payload *payload,
    const char *passphrase,size_t length);
bw_vault_result bw_vault_start_open(bw_vault *v,const char *passphrase,size_t length);
/* Requires cached authenticated key from successful create/open. Fresh nonce;
 * same KDF salt/key. No passphrase is cached. No operation when BUSY. */
bw_vault_result bw_vault_start_update(bw_vault *v,const bw_vault_payload *payload);
/* Use the just-authenticated internal payload without exporting seed/PIN.
 * Exactly one field must be supplied; encryption on next step wipes plaintext. */
bw_vault_result bw_vault_start_metadata_update(bw_vault *v,
    const char wallet_name[33],const char recognition_word[33]);
bw_vault_result bw_vault_start_delete(bw_vault *v);
/* <=128 PBKDF2 rounds OR one write OR up to two bounded read callbacks per step. Flash erase itself is
 * bounded by the adapter, not made asynchronous by this portable interface. */
bw_vault_result bw_vault_step(bw_vault *v);
/* Available only after authenticated open, once. Root must verify stored PIN
 * before HD/session admission. Rejected output is always cleared. */
bool bw_vault_take_payload(bw_vault *v,bw_vault_payload *out);
/* Erases RAM context including key. Partial writes remain visible as CORRUPT
 * on re-init; cancellation never silently chooses an older committed slot. */
void bw_vault_clear(bw_vault *v);
#endif
