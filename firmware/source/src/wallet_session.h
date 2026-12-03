#ifndef BW_WALLET_SESSION_H
#define BW_WALLET_SESSION_H

#include "wallet_core.h"
#include "wallet_entropy.h"
#include "wallet_hd.h"
#include "bw_firmware_check.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define BW_SESSION_WORDS 24u
#define BW_SESSION_WORDS_PER_PAGE 4u
#define BW_SESSION_CHALLENGES 3u
#define BW_SESSION_PREFIX_MAX 4u
#define BW_SESSION_EXPORT_CAPACITY 1024u
#define BW_SESSION_NAME_BYTES 33u
#define BW_SESSION_NAME_GLYPHS 16u

typedef enum {
    BW_SESSION_EMPTY=0, BW_SESSION_DICE, BW_SESSION_WORDS_SHOW,
    BW_SESSION_BACKUP_CHECK, BW_SESSION_WALLET_READY,
    BW_SESSION_RECOVERY, BW_SESSION_REPLACE_CONFIRM,
    BW_SESSION_RECOVERY_PASSPHRASE_CHOICE, BW_SESSION_PASSPHRASE_REQUIRED
} bw_session_phase;
typedef enum {
    BW_SESSION_OK=0, BW_SESSION_DENIED, BW_SESSION_INPUT,
    BW_SESSION_NEEDS_DELETE, BW_SESSION_INCOMPLETE, BW_SESSION_FAILED,
    BW_SESSION_BOUNDARY
} bw_session_result;
typedef enum { BW_SESSION_SOURCE_HW=0, BW_SESSION_SOURCE_DICE,
               BW_SESSION_SOURCE_DICE_MIX, BW_SESSION_SOURCE_RECOVERY } bw_session_source;

/* Secure RAM only. Never map this struct to USB/nonsecure memory or log it.
 * Core and HD engine are single-instance trusted services. */
typedef struct {
    bw_wallet_core *core;
    bw_session_phase phase;
    bw_session_source pending_source;
    uint8_t entropy[32];
    char mnemonic[216];
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4201) /* C11 anonymous union; MSVC labels it an extension. */
#endif
    union {
        char recovery[216];
        char bip39_passphrase[216];
    };
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
    char wallet_name[BW_SESSION_NAME_BYTES];
    char recognition_word[BW_SESSION_NAME_BYTES];
    bwt_hd_public public_data;
    bw_entropy_dice dice;
    bw_fw_report firmware;
    bw_entropy_diag entropy_report;
    uint16_t generated_dice_count;
    uint32_t seen_pages;
    uint8_t challenge_positions[BW_SESSION_CHALLENGES];
    uint8_t challenge_step, recovery_step;
    bool has_wallet, backup_checked, firmware_valid, export_pending;
    bool public_only; /* No entropy/mnemonic/passphrase/PIN retained; no private operation. */
    bool bip39_passphrase_required;
    bool bip39_passphrase_stored; /* Public policy flag; phrase never cached in public mode. */
    uint8_t bip39_passphrase_len;
} bw_wallet_session;

void bw_session_init(bw_wallet_session *s, bw_wallet_core *core);
/* Call on every UI tick. BLOCKED/boundary failure erases all secret state. */
void bw_session_tick(bw_wallet_session *s, uint32_t now_ms, bool boundary_ok);
/* Secure owner only, after verified backup/restore AND successful vault commit
 * if persistence is required. Scrubs entropy, words, passphrase, dice and PIN;
 * preserves public XPUB/account for addresses/export. Never refreshes timeout.
 * A failed transition clears the wallet and blocks the core. Cold legacy vaults
 * need one private derivation before this transition because they store no XPUB. */
bool bw_session_enter_public_mode(bw_wallet_session *s);
void bw_session_poweroff(bw_wallet_session *s);
/* Call only for a validated physical UI action (never during drawing). */
void bw_session_local_activity(bw_wallet_session *s, uint32_t now_ms);
/* Cancel erases incomplete setup/recovery. An established wallet is retained. */
void bw_session_cancel(bw_wallet_session *s);
/* Secure local UI only, after its separate confirmation. Volatile test wallet.
 * Deletion clears wallet, metadata and export permission, but retains test PIN. */
bw_session_result bw_session_local_delete_wallet(bw_wallet_session *s,uint32_t now_ms);
/* Local metadata, never part of the public USB export or BIP39 derivation.
 * Maximum 16 glyphs/32 UTF-8 bytes: letters, digits, space, -_. and German umlauts.
 * Getters require an unlocked, backed-up wallet and clear rejected output. */
bw_session_result bw_session_local_set_name(bw_wallet_session *s,
    const char *name,size_t len,uint32_t now_ms);
bool bw_session_name(bw_wallet_session *s,char *out,size_t capacity);
bw_session_result bw_session_local_set_recognition(bw_wallet_session *s,
    const char *word,size_t len,uint32_t now_ms);
bool bw_session_recognition(bw_wallet_session *s,char *out,size_t capacity);
bw_session_result bw_session_local_new(bw_wallet_session *s,
    bw_session_source source, uint32_t now_ms);
/* Separate physical confirmation after NEEDS_DELETE; erases the prior wallet. */
bw_session_result bw_session_local_replace_confirm(bw_wallet_session *s,
    uint32_t now_ms);
bw_session_result bw_session_local_dice_add(bw_wallet_session *s,
    uint8_t face, uint32_t now_ms);
bw_session_result bw_session_local_dice_finish(bw_wallet_session *s,
    uint32_t now_ms);
uint16_t bw_session_dice_count(const bw_wallet_session *s);
/* Page was actually presented to the physical display; six pages cover 24 words.
 * Presentation does not refresh inactivity time. */
void bw_session_local_page_presented(bw_wallet_session *s, uint8_t page,
    uint32_t now_ms);
bw_session_result bw_session_local_backup_begin(bw_wallet_session *s,
    uint32_t now_ms);
uint8_t bw_session_challenge_index(const bw_wallet_session *s);
bw_session_result bw_session_local_backup_answer(bw_wallet_session *s,
    const char *prefix, size_t len, uint32_t now_ms);
bw_session_result bw_session_local_recovery_begin(bw_wallet_session *s,
    uint32_t now_ms);
bw_session_result bw_session_local_recovery_word(bw_wallet_session *s,
    const char *prefix, size_t len, uint32_t now_ms);
/* The 24th word validates checksum and enters CHOICE without deriving keys.
 * Empty chooses standard BIP39; nonempty ASCII 1..128 chooses hidden wallet. */
bw_session_result bw_session_local_recovery_finish(bw_wallet_session *s,
    const char *passphrase,size_t length,uint32_t now_ms);
/* After cold restore and PIN, derives from retained entropy and supplied phrase.
 * Any valid phrase selects a wallet; correctness cannot be inferred locally. */
/* Explicit local choice before first storage commit; default false.
 * Requires complete private wallet and the already-confirmed phrase in RAM. */
bool bw_session_local_set_passphrase_storage(bw_wallet_session *s,bool store,uint32_t now_ms);
bw_session_result bw_session_local_passphrase_unlock(bw_wallet_session *s,
    const char *passphrase,size_t length,uint32_t now_ms);
/* Read-only access is gated by READY; draw never refreshes inactivity time.
 * Rejected reads clear caller-owned output, including stale public data. */
bool bw_session_word(const bw_wallet_session *s, unsigned index,
    char *out, size_t capacity);
bool bw_session_public(const bw_wallet_session *s, bwt_hd_public *out);
bool bw_session_address(const bw_wallet_session *s, unsigned branch,
    uint32_t index, char *out, size_t capacity);
bw_session_result bw_session_local_firmware_check(bw_wallet_session *s,
    uint32_t now_ms);
bool bw_session_firmware(const bw_wallet_session *s, bw_fw_report *out);
/* No host-facing gateway: only Secure physical UI may authorize one export.
 * Lock, cancel, replacement and boundary failures revoke the ticket. */
bw_session_result bw_session_local_export_confirm(bw_wallet_session *s,uint32_t now_ms);
bool bw_session_take_export(bw_wallet_session *s,char *out,size_t capacity,size_t *length);

#endif
