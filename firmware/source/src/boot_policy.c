/* SPDX-License-Identifier: Apache-2.0
 * Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS */
#include "boot_policy.h"
#include <stddef.h>

bool bw_boot_policy_status_ok(const bw_boot_policy_status *s, bool production) {
    if (s == NULL || s->chip_revision != 3u || s->rom_revision != 4u ||
        s->package != 0u || (s->critical & ~BW_POLICY_CRITICAL_MASK) != 0u ||
        (s->debugen & BW_POLICY_DEBUG_MASK) != 0u ||
        (s->debugen_lock & BW_POLICY_DEBUG_MASK) != BW_POLICY_DEBUG_MASK) return false;
    return !production ||
        (s->critical & BW_POLICY_CRITICAL_REQUIRED) == BW_POLICY_CRITICAL_REQUIRED;
}

bool bw_boot_policy_atrans_ok(const uint32_t values[4]) {
    if (values == NULL) return false;
    for (unsigned i = 0; i < 4u; ++i)
        if (values[i] != BW_POLICY_ATRANS0 + i * UINT32_C(0x400)) return false;
    return true;
}

bool bw_boot_policy_lock_ok(uint32_t value) {
    return (value & BW_POLICY_SW_LOCK_REQUIRED) == BW_POLICY_SW_LOCK_REQUIRED;
}
