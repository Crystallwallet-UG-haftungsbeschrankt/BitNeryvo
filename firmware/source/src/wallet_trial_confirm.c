#include "wallet_trial_confirm.h"
#include "../../sd-update/handoff-confirm/bw_confirm.h"
#include "wallet_platform.h"
#include "wallet_vault_rp2350.h"
#include "bw_firmware_check.h"
#include "ns_usb/secure_usb.h"
#include "memzero.h"
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "hardware/watchdog.h"
#include "hardware/structs/watchdog.h"
#include "hardware/structs/accessctrl.h"
#include "hardware/structs/otp.h"
#include "hardware/structs/psm.h"
#include "hardware/structs/resets.h"
#if !defined(BWT_R5_AB) || !BWT_R5_AB || !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION
#error "Trial confirmation requires the qualified R5 Secure RAM production policy"
#endif
#define ACCESS (ACCESSCTRL_WATCHDOG_CORE0_BITS|ACCESSCTRL_WATCHDOG_SP_BITS)
static bool used;
static bool isolated(void){
    uint32_t control,ipsr;
    __asm volatile("mrs %0,control\nmrs %1,ipsr":"=r"(control),"=r"(ipsr));
    const uint32_t critical=OTP_CRITICAL_SECURE_BOOT_ENABLE_BITS|OTP_CRITICAL_DEBUG_DISABLE_BITS|OTP_CRITICAL_SECURE_DEBUG_DISABLE_BITS;
    const uint32_t quiet=RESETS_RESET_DMA_BITS|RESETS_RESET_USBCTRL_BITS;
    return !pico_processor_state_is_nonsecure() && get_core_num()==0 && !(control&3u) && !ipsr &&
        (otp_hw->critical&critical)==critical && !otp_hw->debugen &&
        otp_hw->debugen_lock==OTP_DEBUGEN_LOCK_BITS && accessctrl_hw->watchdog==ACCESS &&
        (psm_hw->frce_off&PSM_FRCE_OFF_PROC1_BITS) && !(psm_hw->done&PSM_DONE_PROC1_BITS) &&
        (resets_hw->reset&quiet)==quiet && !(resets_hw->reset_done&quiet) && !bw_ns_usb_active();
}
bool bw_wallet_trial_confirm(void){
    if(used)return false;
    used=true;
    if(!isolated())return false;
    uint32_t saved=save_and_disable_interrupts();
    bw_confirm_message challenge={{0}},second={{0}},response={{0}};
    for(unsigned i=0;i<4;i++)challenge.word[i]=watchdog_hw->scratch[i];
    __dsb();for(unsigned i=0;i<4;i++){second.word[i]=watchdog_hw->scratch[i];watchdog_hw->scratch[i]=0;}
    __dsb();
    uint32_t difference=0,any=0;for(unsigned i=0;i<4;i++){difference|=challenge.word[i]^second.word[i];any|=challenge.word[i];}
    bool clear=true;for(unsigned i=0;i<4;i++)clear&=watchdog_hw->scratch[i]==0;
    if(difference || !clear){memzero(&challenge,sizeof challenge);memzero(&second,sizeof second);restore_interrupts(saved);return false;}
    if(!any){restore_interrupts(saved);return true;}
    boot_info_t info;bw_fw_report report;
    /* The chain image's signed/verified diagnostic is ROM-owned. Reaching this
     * function through a direct PC, normal app boot, or stale ACK is insufficient. */
    bool health=challenge.word[0]==BW_CONFIRM_CHALLENGE && isolated() &&
        rom_get_boot_info(&info) && info.boot_type==BOOT_TYPE_CHAINED_FLAG && info.partition>=2 && info.partition<=3 &&
        info.diagnostic_partition_index==BOOT_PARTITION_WINDOW &&
        (info.boot_diagnostic&(BOOT_DIAGNOSTIC_IMAGE_DEF_VERIFIED_OK|BOOT_DIAGNOSTIC_IMAGE_LAUNCHED))==
            (BOOT_DIAGNOSTIC_IMAGE_DEF_VERIFIED_OK|BOOT_DIAGNOSTIC_IMAGE_LAUNCHED) &&
        !(info.boot_diagnostic&BOOT_DIAGNOSTIC_IMAGE_CONDITION_FAILURE) &&
        bw_wallet_platform_boundary_ok() && bw_firmware_check_run(&report) &&
        bw_vault_rp2350_update_layout_ok() && bw_confirm_response(&challenge,&response);
    memzero(&challenge,sizeof challenge);memzero(&second,sizeof second);memzero(&report,sizeof report);
    if(!health){memzero(&response,sizeof response);restore_interrupts(saved);return false;}
    /* No externally controllable code runs after the capability becomes ACK. */
    for(unsigned i=1;i<4;i++)watchdog_hw->scratch[i]=response.word[i];
    __dsb();watchdog_hw->scratch[0]=BW_CONFIRM_ACK;__dsb();
    bool match=isolated();for(unsigned i=0;i<4;i++)match&=watchdog_hw->scratch[i]==response.word[i];
    memzero(&response,sizeof response);
    if(!match){for(unsigned i=0;i<4;i++)watchdog_hw->scratch[i]=0;restore_interrupts(saved);return false;}
    watchdog_reboot(0,0,0);
    for(;;)__wfi();
}
