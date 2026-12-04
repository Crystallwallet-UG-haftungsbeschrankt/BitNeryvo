/* SPDX-License-Identifier: Apache-2.0 */
#include "bn_flash_profile.h"
#include "pico.h"
#include "hardware/flash.h"
#if !PICO_RP2350 || !defined(__ARM_FEATURE_CMSE) || __ARM_FEATURE_CMSE!=3
#error "This SFDP adapter requires RP2350 Secure ARM"
#endif

bool __no_inline_not_in_flash_func(bn_sfdp_rp2350_read)(void *context,uint32_t address,
                                                      uint8_t *out,size_t length){
    if(context || !out || !length || length>BN_SFDP_MAX_READ || address>0xffffffu ||
       length>UINT32_C(0x1000000)-address)return false;
    uint8_t tx[5+BN_SFDP_MAX_READ]={0},rx[5+BN_SFDP_MAX_READ]={0};
    tx[0]=0x5a;tx[1]=(uint8_t)(address>>16);tx[2]=(uint8_t)(address>>8);tx[3]=(uint8_t)address;
    /* tx[4]: exactly 8 dummy clocks; rx[0..4] are discarded. No normal flash
     * data read, write-enable, mode switch, erase/program or OTP command. */
    flash_do_cmd(tx,rx,length+5u);
    for(size_t i=0;i<length;++i)out[i]=rx[i+5u];
    return true;
}
