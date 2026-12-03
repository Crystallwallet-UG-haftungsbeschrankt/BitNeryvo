/* Experimental Bitcoin MAINNET wallet. Optional DEV vault stores an encrypted
 * wallet in two reserved flash sectors; keys/passphrases stay Secure-only.
 * USB runs only in the isolated, bounded polling Nonsecure service. */
#include "wallet_hd_ui.h"
#include "bwt_ui_text.h"
#include "wallet_platform.h"
#include "wallet_blinding.h"
#include "wallet_diagnostics_gate.h"
#include "bw_board.h"
#include "audio_lab.h"
#if defined(BWT_SD_PUBLIC_EXPORT)
#include "card_export.h"
#include "media/bw_sd_media_backend.h"
#endif
#include "pico/stdlib.h"
#include "memzero.h"
#include "sha2.h"
#include "ns_usb/secure_usb.h"
#include "tz_probe.h"
#include "hardware/structs/m33.h"
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "hardware/watchdog.h"
#include "hardware/structs/watchdog.h"
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "wallet_trial_confirm.h"
#endif
#endif
#include <string.h>
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#include "wallet_signing.h"
#include "wallet_sign_transport.h"
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
#include "wallet_storage.h"
#include "wallet_vault_rp2350.h"
#endif

static bw_wallet_core core;
static bw_wallet_session session;
static bw_wallet_hd_ui ui;
static bool panel_ready;
static uint32_t boot_diagnostic;
static uint32_t diagnostics_fault; /* Public failed-test bitmask, sticky until reset. */
static uint32_t diagnostics_reason, diagnostics_status, diagnostics_blocks, diagnostics_elapsed;
static void cv_clear(void *ctx,uint16_t color) {(void)ctx;bw_board_clear(color);}
static void cv_rect(void *ctx,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color) {
    (void)ctx;bw_board_rect(x,y,w,h,color);
}
static void cv_text(void *ctx,uint16_t x,uint16_t y,const char *s,uint16_t color) {
    (void)ctx;bw_board_text(x,y,s,color);
}
static void cv_small(void *ctx,uint16_t x,uint16_t y,const char *s,uint16_t color) {
    (void)ctx;bw_board_text_small(x,y,s,color);
}
static void cv_mono(void *ctx,uint16_t x,uint16_t y,uint16_t w,uint16_t h,const uint8_t *p,uint16_t color) {
    (void)ctx;bw_board_mono_bitmap(x,y,w,h,p,color);
}
static const bw_wallet_canvas canvas={cv_clear,cv_rect,cv_text,cv_small,cv_mono,NULL};
static uint32_t now_ms(void) {return to_ms_since_boot(get_absolute_time());}
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
bool bw_export_usb_gate(void) {
    return (ui.page==BW_HDUI_EXPORT || ui.page==BW_HDUI_EXPORT_CONFIRM) &&
#if defined(BWT_SD_PUBLIC_EXPORT)
        !ui.export_sd &&
#endif
        core.initialized && core.state==BW_WALLET_READY &&
        (uint32_t)(now_ms()-core.activity_ms)<BW_WALLET_SESSION_MS &&
        session.has_wallet && session.backup_checked &&
        session.phase==BW_SESSION_WALLET_READY &&
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        session.public_only && !bw_storage_sign_active() && bw_storage_status()==BW_STORAGE_READY &&
#endif
        bw_wallet_platform_boundary_ok();
}
#endif
#if defined(BWT_SD_PUBLIC_EXPORT)
static bool sd_export_authorized(void) {
    return ui.page==BW_HDUI_EXPORT && ui.export_sd && ui.export_presented &&
           core.initialized && core.state==BW_WALLET_READY &&
           (uint32_t)(now_ms()-core.activity_ms)<BW_WALLET_SESSION_MS &&
           session.has_wallet && session.backup_checked && session.public_only &&
           session.phase==BW_SESSION_WALLET_READY && bw_storage_status()==BW_STORAGE_READY &&
           !bw_storage_sign_active() && !bw_storage_manage_active() &&
           !bw_ns_usb_active() && bw_wallet_platform_boundary_ok();
}
#endif
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
static uint32_t signing_counter,signing_operation;
static bool signing_page_was_active,signing_result_read;
static bwt_signing_ticket signing_ticket;

static bool signing_session_ok(void) {
    uint32_t now=now_ms();
    return signing_operation && ui.page==BW_HDUI_SIGNING &&
        core.state==BW_WALLET_READY && core.initialized &&
        (uint32_t)(now-core.activity_ms)<BW_WALLET_SESSION_MS &&
        session.has_wallet && session.backup_checked &&
        session.phase==BW_SESSION_WALLET_READY &&
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        session.public_only && bw_storage_status()==BW_STORAGE_READY &&
#endif
        bw_wallet_platform_boundary_ok();
}
bool bw_signing_usb_gate(void) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(bw_storage_sign_active())return false;
#endif
    return signing_session_ok();
}
bool bwt_signing_platform_gate(uint32_t session_id,uint32_t generation_id,uint32_t *now) {
    if(!now)return false;
    *now=now_ms();
    return session_id==signing_operation && generation_id==signing_operation &&
        !bw_ns_usb_active() && signing_session_ok();
}
static bwt_signing_context signing_context(void) {
    bwt_signing_context context={signing_operation,signing_operation,now_ms(),false};
    context.gates_ok=bwt_signing_platform_gate(context.session_id,context.generation,&context.now_ms);
    return context;
}
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
static size_t signed_length; /* Public result length, never key material. */
static bool private_request_live(void *unused) {
    (void)unused;
    if(ui.sign_phase!=BW_HD_SIGN_BUSY)return false;
    bwt_signing_context context=signing_context();
    return bwt_signing_secret_operation_live(&signing_ticket,&context,ui.sign_review.psbt_sha256);
}
static bool sign_one_request(void *unused,const uint8_t entropy[32],bool phrase_required) {
    (void)unused;
    if(!private_request_live(NULL) || phrase_required!=session.bip39_passphrase_required ||
       (phrase_required!=(session.bip39_passphrase_stored || ui.vault_first_len!=0)) ||
       (session.bip39_passphrase_stored && ui.vault_first_len))return false;
    bw_fw_report pre_sign;
    if(!bw_firmware_check_run(&pre_sign))bw_security_fault();
    bwt_signing_context context=signing_context();
    size_t capacity=0;
    uint8_t *result=bw_ns_usb_sign_result(&capacity);
    /* Start this private operation with fresh coordinate blinding. */
    bw_wallet_blinding_clear();
    char saved[129]={0};size_t saved_len=0;
    bool stored=session.bip39_passphrase_stored;
    bool ok=false;
    if(result && (!stored || bw_storage_sign_stored_phrase(saved,&saved_len))) {
        ok=bwt_signing_execute_passphrase(&signing_ticket,&context,entropy,
            stored?saved:ui.vault_first,stored?saved_len:ui.vault_first_len,
            phrase_required,result,capacity,&signed_length);
        if(!ok && bwt_signing_credential_mismatch())bw_storage_sign_credential_wrong();
    }
    memzero(saved,sizeof saved);
    memzero(ui.vault_first,sizeof ui.vault_first);ui.vault_first_len=0;
    bw_wallet_blinding_clear();
    return ok;
}
#endif
static void signing_abort(void) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_storage_sign_cancel();signed_length=0;
#endif
    bw_ns_usb_cancel();bwt_signing_clear();bw_wallet_blinding_clear();
    memzero(&signing_ticket,sizeof signing_ticket);
    signing_operation=0;signing_result_read=false;
}
static void signing_input_error(void) {
    /* Invalid host input / wrong local password terminates this operation.
     * It is not evidence of an authenticated session-integrity violation. */
    signing_abort();bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_ERROR);
}
static void signing_error(void) {
    signing_abort();
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_storage_lock_session();
#else
    bw_wallet_lock(&core);bw_session_poweroff(&session);
#endif
    bw_wallet_hd_ui_wipe(&ui);
    bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_ERROR);
}
static void signing_process(void) {
    bool page_active=ui.page==BW_HDUI_SIGNING && core.state==BW_WALLET_READY &&
        session.has_wallet && session.backup_checked && session.phase==BW_SESSION_WALLET_READY;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    page_active=page_active && bw_storage_status()==BW_STORAGE_READY &&
        !bw_storage_manage_active();
#endif
    if(!page_active) {
        if(signing_page_was_active || signing_operation)signing_abort();
        signing_page_was_active=false;return;
    }
    if(!signing_page_was_active) {
        signing_page_was_active=true;signing_abort();
        if(signing_counter>=UINT32_MAX-1u){signing_error();return;}
        signing_operation=++signing_counter;
        bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_WAIT_UPLOAD);
        if(!bw_ns_usb_sign_begin(false))signing_error();
        return;
    }
    if(!signing_operation)return; /* Explicit leave/reopen required after failure. */
    if(!signing_session_ok()){signing_error();return;}
    if(ui.sign_phase==BW_HD_SIGN_WAIT_UPLOAD) {
        if(bw_ns_usb_active())bw_ns_usb_poll();
        if(bw_ns_usb_active())return;
        size_t length=0;
        const uint8_t *input=bw_ns_usb_sign_input(&length);
        bwt_signing_context context=signing_context();
        /* Local public account comes from the same unlocked Secure session.
         * No host fingerprint/key/path can substitute it. USB is already reset. */
        if(!context.gates_ok){signing_error();return;}
        if(!input || bwt_signing_open(input,length,&session.public_data,&context,&signing_ticket,
               &ui.sign_review)!=BWT_PSBT_OK) {
            signing_input_error();return;
        }
        if(!bw_ns_usb_sign_consume()){signing_error();return;}
        if(!bw_wallet_hd_ui_sign_review(&ui,&ui.sign_review))signing_error();
    } else if(ui.sign_phase==BW_HD_SIGN_REVIEW ||
              ui.sign_phase==BW_HD_SIGN_PHRASE || ui.sign_phase==BW_HD_SIGN_PASSWORD
#if !defined(BWT_PERSISTENT_VAULT) || !BWT_PERSISTENT_VAULT
              || ui.sign_phase==BW_HD_SIGN_BUSY
#endif
              ) {
        bwt_signing_context context=signing_context();
        bwt_signing_tick(&context);
        if(!bwt_signing_get(&signing_ticket,&context,&ui.sign_review)) {
            signing_error();return;
        }
        if(ui.sign_phase==BW_HD_SIGN_REVIEW && ui.sign_request) {
            ui.sign_request=false;
            if(!bwt_signing_approve(&signing_ticket,&context)){signing_error();return;}
            /* Only an accepted fresh local approval refreshes wallet inactivity.
             * The signer's absolute review deadline is never renewed here. */
            bw_session_local_activity(&session,context.now_ms);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
            bw_wallet_hd_ui_sign_phase(&ui,session.bip39_passphrase_required && !session.bip39_passphrase_stored?
                BW_HD_SIGN_PHRASE:BW_HD_SIGN_PASSWORD);
        } else if(ui.sign_phase==BW_HD_SIGN_PASSWORD && ui.sign_credentials_ready) {
            ui.sign_credentials_ready=false;
            bw_fw_report before_open;
            if(!bw_firmware_check_run(&before_open))bw_security_fault();
            context=signing_context();
            if(!bwt_signing_begin_secret_operation(&signing_ticket,&context,ui.sign_review.psbt_sha256)) {
                signing_error();return;
            }
            bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_BUSY);
            bool started=bw_storage_sign_begin(ui.vault_input,ui.vault_len,context.now_ms,
                private_request_live,sign_one_request,NULL);
            memzero(ui.vault_input,sizeof ui.vault_input);ui.vault_len=0;
            if(!started) {
                bw_vault_result result=bw_storage_sign_result();
                if(result==BW_VAULT_INPUT)signing_input_error();
                else signing_error();
            }
#else
            bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_BUSY);
        } else if(ui.sign_phase==BW_HD_SIGN_BUSY && ui.sign_busy_presented) {
            /* Verify the measured Secure image and the isolated USB image
             * again immediately before this locally approved key operation. */
            bw_fw_report pre_sign;
            if(!bw_firmware_check_run(&pre_sign))bw_security_fault();
            context=signing_context();
            size_t capacity=0,length=0;
            uint8_t original[32];memcpy(original,ui.sign_review.psbt_sha256,sizeof original);
            uint8_t *result=bw_ns_usb_sign_result(&capacity);
            bool ok=result && bwt_signing_execute_passphrase(&signing_ticket,&context,session.entropy,
                session.bip39_passphrase,session.bip39_passphrase_len,
                session.bip39_passphrase_required,result,capacity,&length) && bw_signing_usb_gate() &&
                bw_ns_usb_sign_publish(length,original);
            memzero(original,sizeof original);memzero(&signing_ticket,sizeof signing_ticket);
            if(!ok){signing_error();return;}
            bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_RESULT);
            if(!bw_ns_usb_sign_begin(true))signing_error();
#endif
        }
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    } else if(ui.sign_phase==BW_HD_SIGN_BUSY) {
        if(bw_storage_sign_active())return;
        /* Storage has erased the one-use plaintext before result USB opens. */
        if(bw_storage_sign_result()==BW_VAULT_AUTH) {
            signing_input_error();return;
        }
        if(!signed_length || bw_storage_sign_result()!=BW_VAULT_OK ||
           !bw_signing_usb_gate() || !bw_ns_usb_sign_publish(signed_length,ui.sign_review.psbt_sha256)) {
            signing_error();return;
        }
        signed_length=0;memzero(&signing_ticket,sizeof signing_ticket);
        bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_RESULT);
        if(!bw_ns_usb_sign_begin(true))signing_error();
#endif
    } else if(ui.sign_phase==BW_HD_SIGN_RESULT) {
        if(bw_ns_usb_active())bw_ns_usb_poll();
        if(bw_ns_usb_sign_state()==BW_SIGN_DONE)signing_result_read=true;
        if(!bw_ns_usb_active()) {
            bool read=signing_result_read;
            if(!read){signing_error();return;}
            signing_abort();bw_wallet_hd_ui_sign_phase(&ui,BW_HD_SIGN_DONE);
        }
    }
}
#endif
static void diagnostic_line(uint16_t y,const char *label,uint32_t value) {
    static const char hex[]="0123456789ABCDEF";
    char buf[9];
    for(unsigned i=0;i<8;++i)buf[i]=hex[(value>>(28u-i*4u))&15u];
    buf[8]=0;bw_board_text_small(14,y,label,0xffff);
    bw_board_text_small(142,y,buf,0xffff);
}

static bool diagnostics_allowed(uint32_t now,bool boundary_ok) {
    bw_diagnostics_gate gate={0};
    gate.local_page=ui.page==BW_HDUI_DIAGNOSTICS;
    gate.core_ready=core.initialized && core.state==BW_WALLET_READY;
    gate.session_idle=!session.export_pending &&
        ((!session.has_wallet && session.phase==BW_SESSION_EMPTY) ||
         (session.has_wallet && session.backup_checked && session.phase==BW_SESSION_WALLET_READY));
    gate.storage_idle=true;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    gate.storage_idle=!bw_storage_sign_active() && !bw_storage_manage_active() &&
        ((bw_storage_status()==BW_STORAGE_READY && session.public_only) ||
         (bw_storage_status()==BW_STORAGE_EMPTY && !session.has_wallet));
#endif
    gate.usb_idle=!bw_ns_usb_active();
    gate.signing_idle=true;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    gate.signing_idle=signing_operation==0u && !signing_page_was_active;
#endif
    gate.secure_core0=get_core_num()==0u && !pico_processor_state_is_nonsecure();
    gate.boundary_ok=boundary_ok;
    gate.now_ms=now;gate.activity_ms=core.activity_ms;
    return bw_diagnostics_gate_allows(&gate);
}

static void diagnostics_process(void) {
    if(!ui.diagnostics_request && ui.diagnostics.state!=BW_DIAG_RUNNING)return;
    uint32_t now=now_ms();
    bool boundary_ok=bw_wallet_platform_boundary_ok();
    if(!boundary_ok)bw_security_fault();
    if(!diagnostics_allowed(now,boundary_ok)) {
        ui.diagnostics_request=false;ui.diagnostics_presented=false;
        if(ui.diagnostics.state!=BW_DIAG_FAIL) {
            bw_diagnostics_cancel(&ui.diagnostics);
            ui.diagnostics.state=BW_DIAG_CANCELLED;
        }
        ui.dirty=true;return;
    }
    if(ui.diagnostics_request) {
        ui.diagnostics_request=false;ui.diagnostics_presented=false;
        bw_diagnostics_start(&ui.diagnostics);
        if(ui.diagnostics.state==BW_DIAG_RUNNING)ui.diagnostics.started_ms=now;
        ui.dirty=true;return; /* Present RUNNING before doing any work. */
    }
    ui.diagnostics.elapsed_ms=(uint32_t)(now-ui.diagnostics.started_ms);
    /* Reserve the existing worst-step allowance before another synchronous
     * batch. Never start a full batch at the edge of the total deadline. */
    if(ui.diagnostics.elapsed_ms>=
       BW_DIAGNOSTICS_MAX_DURATION_MS-BW_DIAGNOSTICS_BUDGET_MS) {
        bw_diagnostics_cancel(&ui.diagnostics);
        ui.diagnostics_presented=false;ui.dirty=true;return;
    }
    if(!ui.diagnostics_presented)return;
    ui.diagnostics_presented=false;
    bw_diagnostics_step(&ui.diagnostics);
    /* No test operation refreshes inactivity or resumes a USB service. */
    boundary_ok=bw_wallet_platform_boundary_ok();
    if(ui.diagnostics.state==BW_DIAG_FAIL) {
        diagnostics_fault=ui.diagnostics.failed_mask;
        diagnostics_reason=ui.diagnostics.failure_reason;
        diagnostics_status=ui.diagnostics.hardware_status;
        diagnostics_blocks=ui.diagnostics.blocks;
        diagnostics_elapsed=(uint32_t)(now_ms()-ui.diagnostics.started_ms);
        bw_security_fault();
    }
    if(!boundary_ok)bw_security_fault();
    now=now_ms();
    ui.diagnostics.elapsed_ms=(uint32_t)(now-ui.diagnostics.started_ms);
    if(ui.diagnostics.elapsed_ms>=BW_DIAGNOSTICS_MAX_DURATION_MS)
        ui.diagnostics.state=BW_DIAG_CANCELLED;
    bw_session_tick(&session,now,boundary_ok);
    if(core.state==BW_WALLET_BLOCKED)bw_security_fault();
    if(!diagnostics_allowed(now,boundary_ok)) {
        bw_diagnostics_cancel(&ui.diagnostics);
        ui.diagnostics.state=BW_DIAG_CANCELLED;
    }
    ui.dirty=true;
}

#if defined(BWT_R5_AB) && BWT_R5_AB
static void service_update_request(void) {
    if(!ui.update_request)return;
    ui.update_request=false;
    bw_fw_report firmware={0};
    uint32_t now=now_ms();
    if(ui.page!=BW_HDUI_UPDATE || ui.update_route!=BW_UPDATE_AB ||
       (uint32_t)(now-ui.update_opened_ms)>=30000u ||
       (uint32_t)(now-core.activity_ms)>=BW_WALLET_SESSION_MS ||
       !core.initialized || core.state!=BW_WALLET_READY ||
       !core.boot.secure_boot_enabled || !core.boot.debug_disabled ||
       !session.public_only || !session.has_wallet || !session.backup_checked ||
       session.phase!=BW_SESSION_WALLET_READY || session.export_pending ||
       bw_storage_status()!=BW_STORAGE_READY || bw_storage_sign_active() ||
       bw_storage_manage_active() || signing_operation || signing_page_was_active ||
       bw_ns_usb_active() || ui.diagnostics.state==BW_DIAG_RUNNING ||
       !bw_wallet_platform_boundary_ok() || !bw_firmware_check_run(&firmware) ||
       !bw_vault_rp2350_update_layout_ok())bw_security_fault();
    /* The card is evaluated on a fresh boot in the supervisor. This handler
     * exposes no USB operation and does not read media or modify flash. */
    bw_ns_usb_emergency_stop();
    bwt_signing_clear();memzero(&signing_ticket,sizeof signing_ticket);
    bw_storage_abort();
    bw_vault_rp2350_disable();
    bw_session_poweroff(&session);
    bw_wallet_hd_ui_wipe(&ui);
    bw_wallet_blinding_clear();
    bw_board_frame_abort();
    memzero(&core,sizeof core);
    memzero(&session,sizeof session);
    memzero(&ui,sizeof ui);
    /* scratch[4..7] belong to the ROM/SDK. No direct-entry PC or SP. */
    watchdog_hw->scratch[0]=UINT32_C(0x42575344);
    watchdog_hw->scratch[1]=~UINT32_C(0x42575344);
    __asm volatile("dsb sy" ::: "memory");
    watchdog_reboot(0,0,0);
    for(;;)__asm volatile("wfi");
}
#endif

void bw_security_fault(void) {
    audio_lab_emergency_off();
    /* Preserve only public fault status before cleanup touches peripherals.
     * Never capture general registers, stack contents or wallet material. */
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
    const uint32_t fault_hfsr=m33_hw->hfsr;
    const uint32_t fault_cfsr=m33_hw->cfsr;
    const uint32_t fault_sfsr=m33_hw->sfsr;
    const uint32_t fault_sfar=m33_hw->sfar;
    const uint32_t fault_bfar=m33_hw->bfar;
    const uint32_t usb_stage=bw_ns_usb_stage;
#endif
    const uint32_t usb_diagnostic=bw_ns_usb_diagnostic;
    bw_ns_usb_emergency_stop();
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    bwt_signing_clear();memzero(&signing_ticket,sizeof signing_ticket);
    signing_operation=0;
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_vault_result storage_error=bw_storage_last_error();
    bw_vault_hw_report storage_hw=bw_vault_rp2350_report();
    bw_storage_abort();
    bw_vault_rp2350_disable();
#endif
    bw_wallet_boundary_failure(&core);
    bw_session_poweroff(&session);
    bw_wallet_hd_ui_wipe(&ui);
    bw_wallet_blinding_clear();
    bw_board_frame_abort();
    if (panel_ready) {
        bw_board_clear(0);
        bw_board_text(14,70,bwt_ui_text("SICHERHEITSSTOPP","SECURITY STOP"),0xf800);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        bool storage_fault=storage_error==BW_VAULT_CORRUPT || storage_error==BW_VAULT_IO;
        bw_board_text_small(14,108,storage_fault?bwt_ui_text("SPEICHERFEHLER","STORAGE ERROR"):bwt_ui_text("WALLET GESPERRT","WALLET LOCKED"),0xffff);
#else
        bw_board_text_small(14,108,bwt_ui_text("WALLET GESPERRT","WALLET LOCKED"),0xffff);
#endif
        bw_board_text_small(14,130,bwt_ui_text("NEUSTART ERFORDERLICH","RESTART REQUIRED"),0xffff);
        if(diagnostics_fault)diagnostic_line(152,bwt_ui_text("RNG/KRYPTO TEST","RNG/CRYPTO TEST"),diagnostics_fault);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(storage_fault)
            bw_board_text_small(14,diagnostics_fault?402:152,bwt_ui_text("KEIN AUTOMATISCHER FALLBACK","NO AUTOMATIC FALLBACK"),0xf800);
        diagnostic_line(422,bwt_ui_text("SPEICHER","STORAGE"),(uint32_t)storage_error);
        diagnostic_line(444,"FLASH HW",(uint32_t)storage_hw.error);
#endif
        diagnostic_line(180,"TZ STAGE",bw_tz_diag_stage);
        diagnostic_line(202,"TZ ERROR",bw_tz_diag_error);
        diagnostic_line(224,"USB DIAG",usb_diagnostic);
#if defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
        diagnostic_line(246,bwt_ui_text("STARTSTATUS","BOOT STATUS"),boot_diagnostic);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(storage_hw.failed)diagnostic_line(268,"GUARD CODE",storage_hw.guard_code);
#endif
#else
        if(!diagnostics_fault) {
        diagnostic_line(246,"HFSR",fault_hfsr);
        diagnostic_line(268,"CFSR",fault_cfsr);
        diagnostic_line(290,"SFSR",fault_sfsr);
        diagnostic_line(312,"SFAR",fault_sfar);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(storage_hw.failed) {
            diagnostic_line(334,"GUARD CODE",storage_hw.guard_code);
            diagnostic_line(356,"GUARD READ",storage_hw.guard_actual);
            diagnostic_line(378,"GUARD WANT",storage_hw.guard_expected);
            diagnostic_line(400,"FLASH ID",storage_hw.jedec_id);
        } else
#endif
        {
            if(usb_stage) {
                diagnostic_line(334,"USB STEP",usb_stage);
                diagnostic_line(356,"ACTUAL",bw_tz_diag_actual);
                diagnostic_line(378,"EXPECTED",bw_tz_diag_expected);
            } else {
                diagnostic_line(334,"ACTUAL",bw_tz_diag_actual);
                diagnostic_line(356,"EXPECTED",bw_tz_diag_expected);
                diagnostic_line(378,"BOOT FLAGS",boot_diagnostic);
            }
            diagnostic_line(400,"BFAR",fault_bfar);
        }
        }
#endif
        if(diagnostics_fault) {
            /* Public acquisition evidence survives ui/session wiping above. */
            diagnostic_line(290,bwt_ui_text("TEST GRUND","TEST REASON"),diagnostics_reason);
            diagnostic_line(312,"RNG ISR",diagnostics_status);
            diagnostic_line(334,bwt_ui_text("RNG BLOECKE","RNG BLOCKS"),diagnostics_blocks);
            diagnostic_line(356,"TEST MS",diagnostics_elapsed);
            bw_board_text_small(14,384,bw_diagnostics_failure_text_locale(diagnostics_reason,bwt_ui_is_english()),0xffff);
        }
        bw_board_fault_display_ready();
    }
    for (;;) __asm volatile("wfi");
}
void isr_hardfault(void) {bw_security_fault();}
#if defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
/* Route fixed architectural faults to wallet lockdown, including RAM cleanup,
 * instead of the SDK's generic breakpoint handlers. */
void isr_nmi(void) {bw_security_fault();}
void isr_memmanage(void) {bw_security_fault();}
void isr_busfault(void) {bw_security_fault();}
void isr_usagefault(void) {bw_security_fault();}
#endif

/* Keep the public export packet off the main loop stack during RNG and UI work. */
static __noinline void publish_public_export(bool protocol_page_active) {
#if !defined(BWT_NATIVE_PROTOCOL) || !BWT_NATIVE_PROTOCOL
    (void)protocol_page_active;
#endif
    char packet[BW_SESSION_EXPORT_CAPACITY];
    uint8_t digest[32];size_t packet_length=0;
    static const char hex[]="0123456789abcdef";
    bw_ns_usb_stage=0x01u;
    if(bw_session_take_export(&session,packet,sizeof packet,&packet_length)) {
        bw_ns_usb_stage=0x02u;
        sha256_Raw((const uint8_t *)packet,packet_length,digest);
        for(size_t i=0;i<sizeof digest;++i) {
            ui.export_hash[2u*i]=hex[digest[i]>>4];
            ui.export_hash[2u*i+1u]=hex[digest[i]&15u];
        }
        ui.export_hash[64]=0;
        bw_ns_usb_stage=0x03u;
#if defined(BWT_SD_PUBLIC_EXPORT)
        if(ui.export_sd) {
            if(!sd_export_authorized())ui.sd_status=BW_SD_IO_ERROR;
            else {
                bw_card_result result=bw_card_export(&session.public_data,packet,
                    packet_length,sd_export_authorized,ui.sd_directory);
                ui.sd_status=result==BW_CARD_OK?BW_SD_SAVED:BW_SD_IO_ERROR;
            }
        } else
#endif
        {
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        ui.export_status=protocol_page_active &&
            bw_ns_usb_protocol_approve((const uint8_t *)packet,packet_length)?2u:4u;
#else
        ui.export_status=bw_ns_usb_begin((const uint8_t *)packet,packet_length)?2u:4u;
#endif
        }
        ui.dirty=true;
    }
#if defined(BWT_SD_PUBLIC_EXPORT)
    else if(ui.export_sd) {ui.sd_status=BW_SD_IO_ERROR;ui.dirty=true;}
#endif
    memzero(packet,sizeof packet);memzero(digest,sizeof digest);
}

int main(void) {
#if defined(BWT_SD_PUBLIC_EXPORT)
    bw_sd_media_init_idle();
#endif
    panel_ready=bw_board_init();
    if (!panel_ready) for (;;) __asm volatile("wfi");
    bw_wallet_boot boot={0};
    bool platform_ok=bw_wallet_platform_boot_check(&boot);
    bw_fw_report firmware={0};
    bool firmware_ok=platform_ok && bw_firmware_check_run(&firmware);
    boot_diagnostic=(boot.revision_accepted?1u:0u)|(boot.usb_disabled?2u:0u)|
        (boot.selftests_ok?4u:0u)|(boot.boundary_readback_ok?8u:0u)|
        (boot.benign_probe_ok?16u:0u)|(boot.boot_status_known?32u:0u)|
        (platform_ok?64u:0u)|(firmware.text_matches?128u:0u)|
        (firmware.ns_matches?256u:0u)|(firmware_ok?512u:0u);
    if (!firmware_ok) boot.boundary_readback_ok=false;
    uint32_t now=now_ms();
    bw_wallet_init(&core,&boot,now);
    if(core.state==BW_WALLET_BLOCKED)bw_security_fault();
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
    if(!bw_wallet_platform_boundary_ok() || bw_ns_usb_active())bw_security_fault();
    audio_startup_chime();
    if(!bw_wallet_platform_boundary_ok())bw_security_fault();
#endif
    bw_session_init(&session,&core);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(core.state==BW_WALLET_BLOCKED)bw_security_fault();
    bw_vault_io vault_io={0};
    if(!bw_vault_rp2350_init(&vault_io) || !bw_storage_init(&session,&vault_io))
        bw_security_fault();
    bw_storage_auth_clock(now_ms);
#endif
#if defined(BWT_R5_AB) && BWT_R5_AB
    if(!bw_wallet_trial_confirm())bw_security_fault();
#endif
    bw_wallet_hd_ui_init(&ui,&session,now);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT && defined(BWT_BOOT_POLICY_PRODUCTION) && BWT_BOOT_POLICY_PRODUCTION
    /* Vault initialization above authenticated device policy and checked the
     * resident layout before this navigation route becomes available. */
#if defined(BWT_R5_AB) && BWT_R5_AB
    ui.update_route=BW_UPDATE_AB;
#else
    ui.update_route=BW_UPDATE_USB;
#endif
#endif
    if(core.state==BW_WALLET_BLOCKED) bw_security_fault();
    now=now_ms();
    uint32_t last_readback=now;
    bool boundary_ok=platform_ok;
    bw_wallet_state last_state=core.state;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    bool protocol_page_was_active=false;
    uint32_t last_usb_diagnostic=now;
#else
    bool export_was_active=false;
#endif
    for (;;) {
        now=now_ms();
        if ((uint32_t)(now-last_readback)>=250u) {
            last_readback=now;
            boundary_ok=boundary_ok && bw_wallet_platform_boundary_ok();
        }
        uint16_t x=0,y=0;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        /* The initial vault open and all private storage operations run
         * with the isolated USB service disconnected. */
        if((ui.page!=BW_HDUI_EXPORT
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
            && ui.page!=BW_HDUI_EXPORT_CONFIRM
#endif
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
            && ui.page!=BW_HDUI_SIGNING
#endif
           ) || core.state!=BW_WALLET_READY ||
           bw_storage_status()!=BW_STORAGE_READY) {
            if(bw_ns_usb_active())bw_ns_usb_cancel();
        }
        bw_storage_tick(now,boundary_ok);
#endif
        bool contact=bw_board_touch(&x,&y);
        bw_wallet_hd_ui_tick(&ui,now,boundary_ok,contact,x,y);
        if(core.state==BW_WALLET_BLOCKED) bw_security_fault();
#if defined(BWT_R5_AB) && BWT_R5_AB
        service_update_request();
#endif
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
        if(ui.security_test_request) {
            uint8_t request=ui.security_test_request;ui.security_test_request=0;
            if(core.state==BW_WALLET_READY && !session.has_wallet &&
               ui.page==BW_HDUI_FIRMWARE) {
                if(request==1u)bw_ns_usb_test_framebuffer();
                else if(request==2u)bw_ns_usb_test_hang();
            }
        }
#endif
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        bool protocol_page_active=core.state==BW_WALLET_READY && boundary_ok &&
#if defined(BWT_SD_PUBLIC_EXPORT)
            !ui.export_sd &&
#endif
            session.has_wallet && session.backup_checked &&
            session.phase==BW_SESSION_WALLET_READY &&
            (ui.page==BW_HDUI_EXPORT || ui.page==BW_HDUI_EXPORT_CONFIRM);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        protocol_page_active=protocol_page_active && session.public_only &&
            !bw_storage_sign_active() && !bw_storage_manage_active() &&
            bw_storage_status()==BW_STORAGE_READY;
#endif
        if(!protocol_page_active) {
            if(bw_ns_usb_active()
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
               && ui.page!=BW_HDUI_SIGNING
#endif
               )bw_ns_usb_cancel();
        } else if(!protocol_page_was_active) {
            ui.export_status=bw_ns_usb_protocol_begin()?6u:4u;
            ui.dirty=true;
        }
        /* A timeout/disconnect never silently restarts or renews approval.
         * Leave this page and reopen it to establish a fresh session. */
        protocol_page_was_active=protocol_page_active;
#else
        const bool protocol_page_active=false;
        if(core.state!=BW_WALLET_READY || ui.page!=BW_HDUI_EXPORT) {
            if(bw_ns_usb_active()) bw_ns_usb_cancel();
        }
#endif
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        signing_process();
#endif
        diagnostics_process();
        if(session.export_pending
#if defined(BWT_SD_PUBLIC_EXPORT)
           && (!ui.export_sd || ui.export_presented)
#endif
        ) publish_public_export(protocol_page_active);
        if(bw_ns_usb_active()
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
           && ui.page!=BW_HDUI_SIGNING
#endif
           ) {
            enum bw_usb_status usb=bw_ns_usb_poll();
            if(usb==BW_USB_FAILED){ui.export_status=4;ui.dirty=true;}
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
            uint8_t next=!bw_ns_usb_active()?3u:
                bw_ns_usb_protocol_state()==1u?2u:
                bw_ns_usb_protocol_state()==2u?5u:6u;
            if(ui.export_status!=next){ui.export_status=next;ui.dirty=true;}
#endif
        }
#if !defined(BWT_NATIVE_PROTOCOL) || !BWT_NATIVE_PROTOCOL
        if(export_was_active && !bw_ns_usb_active()) {
            ui.export_status=3;ui.dirty=true;
        }
        export_was_active=bw_ns_usb_active();
#endif
        if (core.state!=last_state) {
            if (core.state!=BW_WALLET_READY) bw_wallet_blinding_clear();
            last_state=core.state;
        }
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        /* Display only public, previously sampled USB state. This has no role
         * in approval or transport decisions and never reads MMIO itself. */
        if(ui.page==BW_HDUI_EXPORT && ui.export_page==4u &&
           (ui.dirty || (uint32_t)(now-last_usb_diagnostic)>=1000u)) {
            bw_ns_usb_snapshot snapshot;
            bw_ns_usb_snapshot_read(&snapshot);
            const uint32_t values[12]={snapshot.started,snapshot.main_ctrl,
                snapshot.muxing,snapshot.pwr,snapshot.sie_ctrl,snapshot.ints_seen,
                snapshot.sie_status,snapshot.dev_addr,snapshot.polls,
                snapshot.last_result,snapshot.connected_seen,snapshot.end_reason};
            if(memcmp(ui.usb_diag,values,sizeof values)!=0) {
                memcpy(ui.usb_diag,values,sizeof values);
                ui.dirty=true;
            }
            last_usb_diagnostic=now;
        }
#endif
        if (ui.dirty) {
            const bool portrait=ui.page==BW_HDUI_IDENTITY;
            if (!(portrait?bw_board_portrait_frame_begin():bw_board_frame_begin())) bw_security_fault();
            /* Operations above may advance time and accept fresh activity.
             * Draw with a fresh timestamp; never feed an older loop time back
             * into the unsigned inactivity calculation. */
            const uint32_t draw_now=now_ms();
            bw_wallet_hd_ui_draw(&ui,&canvas,draw_now);
            /* A restricted transfer is valid only for the public identity
             * page. Fault handling blanks the panel if drawing changed it. */
            if (portrait && ui.page!=BW_HDUI_IDENTITY) bw_security_fault();
            if (!(portrait?bw_board_portrait_frame_end():bw_board_frame_end())) bw_security_fault();
            bw_wallet_hd_ui_frame_presented(&ui,draw_now);
        }
        sleep_ms((ui.page==BW_HDUI_IDENTITY || bw_ns_usb_active())?5u:20u);
    }
}
