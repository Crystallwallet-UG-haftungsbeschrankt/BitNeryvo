#ifndef BW_WALLET_HD_UI_H
#define BW_WALLET_HD_UI_H

#include "wallet_session.h"
#include "wallet_diagnostics.h"
#include "wallet_ui.h" /* Reuse the existing physical canvas ABI. */
#include "bwt_ui_text.h"
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#include "wallet_psbt_review.h"
typedef enum { BW_HD_SIGN_IDLE=0, BW_HD_SIGN_WAIT_UPLOAD=1,
    BW_HD_SIGN_REVIEW=2, BW_HD_SIGN_BUSY=3, BW_HD_SIGN_RESULT=4,
    BW_HD_SIGN_DONE=5, BW_HD_SIGN_ERROR=6,
    BW_HD_SIGN_PHRASE, BW_HD_SIGN_PASSWORD } bw_hd_sign_phase;
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
#include "wallet_storage.h"
#endif

typedef enum {
    BW_HDUI_BOOT=0, BW_HDUI_BLOCKED, BW_HDUI_PIN, BW_HDUI_HOME,
    BW_HDUI_SOURCE, BW_HDUI_DICE, BW_HDUI_WORDS, BW_HDUI_CHALLENGE,
    BW_HDUI_RECOVERY, BW_HDUI_ADDRESS, BW_HDUI_EXPORT_CONFIRM, BW_HDUI_EXPORT,
    BW_HDUI_FIRMWARE, BW_HDUI_REPLACE, BW_HDUI_MORE,
    BW_HDUI_SIGNING, BW_HDUI_DELETE_CONFIRM, BW_HDUI_NAME,
    BW_HDUI_RECOGNITION, BW_HDUI_RECOGNITION_SHOW
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    ,BW_HDUI_VAULT_OPEN, BW_HDUI_VAULT_CREATE, BW_HDUI_VAULT_CONFIRM,
    BW_HDUI_VAULT_BUSY, BW_HDUI_VAULT_ERROR, BW_HDUI_VAULT_REPLACE_INFO,
    BW_HDUI_MANAGE_PASSWORD, BW_HDUI_MANAGE_BUSY, BW_HDUI_MANAGE_RESULT,
    BW_HDUI_PHRASE_STORAGE, BW_HDUI_MANAGE_PHRASE, BW_HDUI_AUTH_WAIT
#endif
    ,BW_HDUI_IDENTITY, BW_HDUI_PASSPHRASE_CHOICE, BW_HDUI_PASSPHRASE_ENTER,
    BW_HDUI_PASSPHRASE_CONFIRM, BW_HDUI_PASSPHRASE_UNLOCK, BW_HDUI_IMPORT_VERIFY,
    BW_HDUI_DIAGNOSTICS, BW_HDUI_UPDATE, BW_HDUI_DONATION,
    BW_HDUI_LANGUAGE
} bw_hd_ui_page;
typedef enum { BW_UPDATE_UNKNOWN, BW_UPDATE_USB, BW_UPDATE_AB } bw_update_route;
typedef struct {
    bw_wallet_session *session;
    bw_hd_ui_page page;
    bw_hd_ui_page language_return;
    bw_wallet_state observed_core;
    bool touch_down, require_release, dirty, name_lower, recognition_acknowledged;
    uint8_t release_polls, word_page, export_page, identity_frame;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    uint8_t firmware_page;
    bw_update_route update_route;
    bool update_presented, update_request;
    uint32_t update_opened_ms;
#endif
    uint8_t selected_branch;
    /* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
     * SPDX-License-Identifier: Apache-2.0 */
    uint8_t donation_index; /* Independent of the derived wallet address index. */
    uint32_t address_index, started_ms;
    bw_session_source source;
    char entry[13];
    uint8_t entry_len;
    char name_entry[33]; /* Volatile edit buffer; session owns the saved wallet name. */
    uint8_t name_bytes, name_glyphs;
    bw_session_result last_result;
    char export_hash[65];
#if defined(BWT_SD_PUBLIC_EXPORT)
    bool export_sd, export_presented;
    enum { BW_SD_WAIT, BW_SD_SAVED, BW_SD_IO_ERROR } sd_status;
    char sd_directory[9];
#endif
    uint32_t usb_diag[12]; /* Secure-only USB diagnostics copied by main; public register values. */
    uint8_t export_status; /* 0 idle, 1 pending, 2 available, 3 ended, 4 failed,
                           * protocol only: 5 released (not PC ACK), 6 unarmed */
    uint8_t security_test_request; /* physical UI only, empty wallet only */
    bw_diagnostics_report diagnostics; /* Public test status only; no test bytes. */
    bool diagnostics_request, diagnostics_presented;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    bw_hd_sign_phase sign_phase;
    bwt_psbt_review sign_review; /* One Secure-only public review copy. */
    uint16_t sign_seen; /* Output pages, summary, confirmation; presented only. */
    uint8_t sign_page;
    bool sign_request, sign_busy_presented, sign_credentials_ready;
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_storage_state observed_storage;
    unsigned observed_progress;
    unsigned wait_minutes;
    bw_storage_manage_action manage_action;
    char manage_text[33];
    uint32_t manage_started_ms, manage_seen_ms;
    bool manage_presented;
#endif
    /* Mutually exclusive local keyboards share their Secure edit buffers. */
    char vault_input[129u];
    char vault_first[129u];
    uint8_t vault_len, vault_first_len;
    bool vault_lower, vault_mismatch, phrase_symbols, import_pending_new, phrase_overflow;
    bool vault_revealed; /* Local keyboard view only; reset when its edit field is wiped. */
    uint8_t vault_view_start; /* First visible byte when paging through a long secret. */
} bw_wallet_hd_ui;

void bw_wallet_hd_ui_init(bw_wallet_hd_ui *ui, bw_wallet_session *session,
    uint32_t now_ms);
/* Physical contact only. One action per fresh release after screen/state change. */
void bw_wallet_hd_ui_tick(bw_wallet_hd_ui *ui, uint32_t now_ms,
    bool boundary_ok, bool contact, uint16_t x, uint16_t y);
void bw_wallet_hd_ui_draw(bw_wallet_hd_ui *ui,
    const bw_wallet_canvas *canvas, uint32_t now_ms);
/* Call after successful board frame_end; marks visible word pages as presented. */
void bw_wallet_hd_ui_frame_presented(bw_wallet_hd_ui *ui, uint32_t now_ms);
void bw_wallet_hd_ui_wipe(bw_wallet_hd_ui *ui);
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
/* A trusted Secure parser supplies the review; sets REVIEW and invalidates
 * all older presentation/approval tickets. Never call from NS/USB data. */
bool bw_wallet_hd_ui_sign_review(bw_wallet_hd_ui *ui,
    const bwt_psbt_review *review);
void bw_wallet_hd_ui_sign_phase(bw_wallet_hd_ui *ui,bw_hd_sign_phase phase);
#endif

#endif
