#ifndef BW_WALLET_DEVICE_POLICY_H
#define BW_WALLET_DEVICE_POLICY_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#if defined(BWT_DIY_CHIPID_PRODUCTION) && BWT_DIY_CHIPID_PRODUCTION
#if !defined(BWT_BOOT_POLICY_PRODUCTION) || !BWT_BOOT_POLICY_PRODUCTION || (defined(BWT_R5_AB) && BWT_R5_AB)
#error "DIY Chip-ID policy is restricted to the production Legacy partition profile"
#endif
#endif
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "r5_layout.h"
#endif

static inline bool bw_device_enrolled(uint32_t low, uint32_t high) {
    uint64_t id = ((uint64_t)high << 32) | low;
#if defined(BWT_DIY_CHIPID_PRODUCTION) && BWT_DIY_CHIPID_PRODUCTION
    /* Only the dedicated DIY profile accepts a valid ROM chip identity from
     * each compatible board. The caller verifies the ROM response, revision,
     * package, JEDEC and exact resident Legacy partition layout separately. */
    return id != 0u && id != UINT64_MAX;
#else
    switch (id) {
    case 0:
    case UINT64_MAX:
        return false;
#define BW_ENROLLED_DEVICE(value) case UINT64_C(value): return true;
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "../board/r5_enrolled_devices.inc"
#else
#include "../board/enrolled_devices.inc"
#endif
#undef BW_ENROLLED_DEVICE
    default:
        return false;
    }
#endif
}

/* A complete ROM GET_SYS_INFO response is required before interpreting the
 * chip ID. The caller separately checks silicon, package, JEDEC and PT. */
static inline bool bw_device_rom_identity_ok(const uint32_t *words, int count,
                                              uint32_t expected_flags) {
    return words && count == 5 && words[0] == expected_flags &&
        bw_device_enrolled(words[2],words[3]);
}

/* GET_PARTITION_TABLE_INFO with PT_INFO, LOCATION_AND_FLAGS and ID.
 * Two permission copies, sector range, family, links and 64-bit ID for each
 * partition must agree with the signed three-partition layout. */
#if defined(BWT_R5_AB) && BWT_R5_AB
enum { BW_RELEASE_PT_FLAGS = 0x31, BW_RELEASE_PT_WORDS = BW_R5_LAYOUT_WORDS };
static inline bool bw_device_layout_ok(const uint32_t *words, int count) {
    return bw_r5_layout_matches(words, count);
}
#else
enum { BW_RELEASE_PT_FLAGS = 0x31, BW_RELEASE_PT_WORDS = 16 };
static inline bool bw_device_layout_ok(const uint32_t *words, int count) {
    static const uint32_t expected_partitions[] = {
        0xc41fe002u, 0xc4021001u, 1u, 0u, /* WALLET */
        0x01ffa100u, 0x00001001u, 2u, 0u, /* RESERVED */
        0x0dffeffeu, 0x0c001001u, 3u, 0u  /* VAULT */
    };
    return words && count == BW_RELEASE_PT_WORDS &&
        words[0] == BW_RELEASE_PT_FLAGS && words[1] == 0x103u &&
        (words[2] & 0xfc000000u) == 0 && words[3] == 0x8000u &&
        memcmp(words + 4, expected_partitions, sizeof expected_partitions) == 0;
}
#endif
#endif
