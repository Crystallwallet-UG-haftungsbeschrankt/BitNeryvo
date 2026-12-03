#ifndef BW_WALLET_STORAGE_H
#define BW_WALLET_STORAGE_H
#include "wallet_session.h"
#include "wallet_vault.h"

/* Single Secure main loop only; no USB API. Persisted wallets retain only
 * public session data after authentication. A lock requires a fresh storage
 * passphrase and PIN. Unsaved setup is discarded on lock. A creation losing
 * local authority stops before another flash step; partial records fail closed.
 * Existing ciphertext/payload formats remain unchanged. */
typedef enum {
    BW_STORAGE_EMPTY=0, BW_STORAGE_LOCKED, BW_STORAGE_PIN_REQUIRED,
    BW_STORAGE_READY, BW_STORAGE_BUSY, BW_STORAGE_ERROR, BW_STORAGE_MANAGING
} bw_storage_state;
bool bw_storage_init(bw_wallet_session *session,const bw_vault_io *io);
bw_storage_state bw_storage_status(void);
/* Shared local credential lock; UINT32_MAX means failed/uninitialized guard.
 * Legacy is RAM-only; factory A/B uses its dedicated Secure attempt partition. */
uint32_t bw_storage_auth_wait_ms(uint32_t now);
/* Secure owner supplies a fresh monotonic time after synchronous HD work. */
void bw_storage_auth_clock(uint32_t (*read_now)(void));
/* Only during synchronous SIGN consume and only for verified account mismatch. */
void bw_storage_sign_credential_wrong(void);
bw_vault_result bw_storage_last_error(void);
/* Local device keyboard only. Never use these as NS/host gateways. */
bool bw_storage_open(const char *passphrase,size_t length,uint32_t now);
bool bw_storage_create(const char *passphrase,size_t length,uint32_t now);
/* Legacy unauthenticated deletion always denied. */
bool bw_storage_delete(uint32_t now);
typedef enum {
    BW_STORAGE_MANAGE_NAME=1, BW_STORAGE_MANAGE_RECOGNITION, BW_STORAGE_MANAGE_DELETE,
    BW_STORAGE_MANAGE_PASSPHRASE_SAVE, BW_STORAGE_MANAGE_PASSPHRASE_CLEAR
} bw_storage_manage_action;
/* Secure local UI only: exit the public menu, collect a fresh storage password
 * and consume a fresh physical final confirmation before begin. live must bind
 * that one-use intent, immutable action/text and maintenance-only route; no
 * signing/USB may be enabled. live receives the current storage-tick timestamp,
 * not a cached UI sample; use it to expire the original UI intent before writes.
 * text is a validated NUL-terminated 33-byte array
 * (NULL only for DELETE); it is copied, and password input is wiped by caller.
 * No entropy, PIN, BIP39 phrase or general authenticated key is returned.
 * READY/AUTH on wrong password; success READY/OK or EMPTY/DELETED. Explicit local cancellation
 * before mutation retains public READY, after mutation relocks/re-reads slots;
 * expired/revoked authority always relocks;
 * incomplete writes fail closed ERROR. Always check state as well as result. */
bool bw_storage_manage_begin(bw_storage_manage_action action,const char text[33],
    const char *passphrase,size_t length,uint32_t now,bool (*live)(void *,uint32_t),void *context);
/* Fresh local intent and storage password. SAVE requires a 1..128 byte ASCII
 * phrase matching the CURRENT full public account after fresh vault auth.
 * CLEAR accepts NULL/0. Neither action changes the selected wallet.
 * Caller immediately wipes phrase/password inputs. No phrase reaches public RAM. */
bool bw_storage_manage_passphrase_begin(bool store,const char *phrase,size_t phrase_length,
    const char *password,size_t password_length,uint32_t now,
    bool (*live)(void *,uint32_t),void *context);
void bw_storage_manage_cancel(void);
bool bw_storage_manage_active(void);
/* Public request identity only; live can compare the displayed immutable
 * request during active ticks. DELETE ignores text. False when inactive. */
bool bw_storage_manage_matches(bw_storage_manage_action action,const char text[33]);
bw_vault_result bw_storage_manage_result(void);
unsigned bw_storage_manage_progress(void);
/* A final, one-use local signing approval must already have been consumed by
 * the trusted signing coordinator. live must revalidate that operation and
 * its immutable review on every call. consume is synchronous and gets only
 * entropy and the BIP39-required flag; it must never retain the entropy pointer.
 * No PIN or metadata is exposed. Both callbacks are Secure-owned, never USB.
 * Caller wipes passphrase input immediately after begin. No flash writes occur.
 * Key/KDF are cleared before consume; consume runs on a later tick than KDF
 * completion, and its scope is wiped on return. The caller owns any transient
 * BIP39 phrase and must clear it separately. */
bool bw_storage_sign_begin(const char *passphrase,size_t length,uint32_t now,
    bool (*live)(void *),bool (*consume)(void *,const uint8_t[32],bool),void *context);
/* Trusted synchronous consume callback only. Copies optional saved phrase;
 * otherwise returns false with zero output. Never a host/NS gateway. */
bool bw_storage_sign_stored_phrase(char out[BW_VAULT_BIP39_MAX+1u],size_t *length);
void bw_storage_sign_cancel(void);
bool bw_storage_sign_active(void);
bw_vault_result bw_storage_sign_result(void);
unsigned bw_storage_sign_progress(void);
/* Step initial KDF/create or the separate signing scope. Signing leaves the
 * public storage state READY on success/wrong password; revoked authority or
 * failed secret work relocks. UI must also check bw_storage_sign_active(). */
void bw_storage_tick(uint32_t now,bool boundary_ok);
/* No flash changes. Call first on security faults before any display output. */
void bw_storage_abort(void);
/* Trusted owner: revoke an established persisted-wallet session after loss of
 * operation authority. Clears private scopes, all session data and PIN; reads
 * existing slots only, never writes/erases. Existing BLOCKED remains BLOCKED.
 * Caller also clears its UI credentials, signer tickets and USB state. */
void bw_storage_lock_session(void);
unsigned bw_storage_progress(void);
#endif
