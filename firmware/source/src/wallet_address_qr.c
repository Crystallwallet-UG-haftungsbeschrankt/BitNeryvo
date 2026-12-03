/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "wallet_address_qr.h"
#include "../vendor/nayuki-qrcodegen/qrcodegen.h"
#include <string.h>
_Static_assert(BW_ADDRESS_QR_BYTES==qrcodegen_BUFFER_LEN_FOR_VERSION(3),"QR buffer mismatch");

bool bw_address_qr_encode(const char *address,uint8_t qr[BW_ADDRESS_QR_BYTES]) {
    uint8_t temp[BW_ADDRESS_QR_BYTES];
    size_t len=0;
    if(!qr)return false;
    memset(qr,0,BW_ADDRESS_QR_BYTES);
    if(!address)return false;
    while(len<43u && address[len])++len;
    if(len!=42u || memcmp(address,"bc1q",4u)!=0)return false;
    /* Byte mode preserves the exact lowercase address. Numeric/alphanumeric
     * modes and variable QR versions are not needed by this wallet's BIP84 UI. */
    memcpy(temp,address,42u);
    bool ok=qrcodegen_encodeBinary(temp,42u,qr,qrcodegen_Ecc_MEDIUM,3,3,
        qrcodegen_Mask_AUTO,false) && qrcodegen_getSize(qr)==29;
    memset(temp,0,sizeof temp);
    if(!ok)memset(qr,0,BW_ADDRESS_QR_BYTES);
    return ok;
}
