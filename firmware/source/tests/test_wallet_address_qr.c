/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "wallet_address_qr.h"
#include "../vendor/nayuki-qrcodegen/qrcodegen.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int zeroed(const uint8_t *p, size_t n) {
    for (size_t i = 0; i < n; ++i) if (p[i]) return 0;
    return 1;
}

int main(void) {
    /* Synthetic 42-byte input. This module checks the display format, not
       the Bech32 checksum or ownership of an address. */
    char address[43];
    memcpy(address, "bc1q", 4);
    memset(address + 4, 'a', 38);
    address[42] = '\0';
    uint8_t qr[BW_ADDRESS_QR_BYTES];
    assert(strlen(address) == 42);
    assert(bw_address_qr_encode(address, qr));
    assert(qrcodegen_getSize(qr) == 29);
    assert(qrcodegen_getModule(qr, 0, 0));
    memset(qr, 0xa5, sizeof qr);
    address[3] = 'p';
    assert(!bw_address_qr_encode(address, qr));
    assert(zeroed(qr, sizeof qr));
    memset(qr, 0xa5, sizeof qr);
    assert(!bw_address_qr_encode("bc1qshort", qr));
    assert(zeroed(qr, sizeof qr));
    memset(qr, 0xa5, sizeof qr);
    assert(!bw_address_qr_encode(NULL, qr));
    assert(zeroed(qr, sizeof qr));
    assert(!bw_address_qr_encode(address, NULL));
    puts("Receive QR: PASS");
    return 0;
}
