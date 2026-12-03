/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "../src/wallet_device_policy.h"
#include <assert.h>
#include <stdio.h>

static bool accepted(uint64_t id) {
    return bw_device_enrolled((uint32_t)id,(uint32_t)(id>>32));
}
static bool listed(uint64_t id, const uint64_t *values, size_t count) {
    for(size_t i=0;i<count;++i)if(values[i]==id)return true;
    return false;
}
static bool rom_ok(uint64_t id, int count, uint32_t flags) {
    uint32_t words[5]={flags,0,(uint32_t)id,(uint32_t)(id>>32),0x0c00};
    return bw_device_rom_identity_ok(words,count,0x5u);
}
int main(void) {
    const uint64_t enrolled[]={
#define BW_ENROLLED_DEVICE(value) UINT64_C(value),
#include "../board/enrolled_devices.inc"
#undef BW_ENROLLED_DEVICE
    };
    assert(sizeof enrolled / sizeof enrolled[0] > 0);
    uint64_t first=UINT64_C(0x12345678abcdef01);
    while(listed(first,enrolled,sizeof enrolled/sizeof enrolled[0]))++first;
    uint64_t second=UINT64_C(0x87654321fedcba98);
    while(listed(second,enrolled,sizeof enrolled/sizeof enrolled[0]))++second;
    assert(!rom_ok(0,5,0x5u));
    assert(!rom_ok(UINT64_MAX,5,0x5u));
    assert(!rom_ok(first,4,0x5u));
    assert(!rom_ok(first,5,0x1u));
    assert(!bw_device_rom_identity_ok(NULL,5,0x5u));
    uint32_t layout[]={0x31u,0x103u,0u,0x8000u,
        0xc41fe002u,0xc4021001u,1u,0u,
        0x01ffa100u,0x00001001u,2u,0u,
        0x0dffeffeu,0x0c001001u,3u,0u};
    assert(bw_device_layout_ok(layout,16));
    layout[15]=1;
    assert(!bw_device_layout_ok(layout,16));
#if defined(BWT_DIY_CHIPID_PRODUCTION) && BWT_DIY_CHIPID_PRODUCTION
    assert(accepted(first) && accepted(second));
    assert(rom_ok(first,5,0x5u) && rom_ok(second,5,0x5u));
    printf("DIY chip-ID policy: PASS (unlisted IDs %016llx, %016llx; invalid ROM responses; Legacy PT)\n",
           (unsigned long long)first,(unsigned long long)second);
#else
    assert(accepted(enrolled[0]));
    assert(!accepted(first) && !accepted(second));
    assert(rom_ok(enrolled[0],5,0x5u));
    puts("Reference enrollment policy: PASS (allowlist unchanged, unknown IDs denied)");
#endif
    return 0;
}
