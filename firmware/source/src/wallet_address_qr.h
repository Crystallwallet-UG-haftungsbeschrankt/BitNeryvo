/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#ifndef BW_WALLET_ADDRESS_QR_H
#define BW_WALLET_ADDRESS_QR_H
#include <stdbool.h>
#include <stdint.h>
#define BW_ADDRESS_QR_BYTES 107u
/* Input: NUL-terminated public Mainnet P2WPKH address, at most 43 readable bytes.
 * Output: Nayuki version-3 matrix, zeroed on any validation/encoding failure. */
bool bw_address_qr_encode(const char *address,uint8_t qr[BW_ADDRESS_QR_BYTES]);
#endif
