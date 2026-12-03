/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * Isolated policy-work candidate; no OTP programming API. */
#ifndef BWT_BOOT_POLICY_H
#define BWT_BOOT_POLICY_H
#include <stdbool.h>
#include <stdint.h>

#define BW_POLICY_CRITICAL_MASK UINT32_C(0x0003007f)
#define BW_POLICY_CRITICAL_REQUIRED UINT32_C(0x00000007)
#define BW_POLICY_DEBUG_MASK UINT32_C(0x0000010f)
#define BW_POLICY_SW_LOCK_REQUIRED UINT32_C(0x0000000d)
#define BW_POLICY_ATRANS0 UINT32_C(0x04000000)

typedef struct {
    uint32_t critical, debugen, debugen_lock;
    uint32_t chip_revision, rom_revision, package;
} bw_boot_policy_status;

bool bw_boot_policy_status_ok(const bw_boot_policy_status *status, bool production);
bool bw_boot_policy_atrans_ok(const uint32_t values[4]);
bool bw_boot_policy_lock_ok(uint32_t value);
/* Hardware boundary: early normalization -> boot preparation -> recurring readback. */
bool bw_boot_policy_prepare(void);
bool bw_boot_policy_boundary_ok(void);
#endif
