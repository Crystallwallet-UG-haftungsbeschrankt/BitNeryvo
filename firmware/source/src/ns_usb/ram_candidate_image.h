/* Candidate-only representation; the reconstructed NS ABI is unchanged. */
#ifndef BW_RAM_CANDIDATE_IMAGE_H
#define BW_RAM_CANDIDATE_IMAGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "ns_usb_image.h"
#if !BW_NS_CANDIDATE_COMPACT
#error "RAM candidate requires its independently reconstructed compact NS source"
#endif
_Static_assert(BW_NS_CODE_SOURCE_SIZE >= 0x140 && BW_NS_CODE_SOURCE_SIZE <= 0x10000, "NS code source bounds");
_Static_assert(BW_NS_DATA_SOURCE_OFFSET == 0x11000, "NS initialized data offset changed");
_Static_assert(BW_NS_DATA_SOURCE_SIZE > 0 && BW_NS_DATA_SOURCE_SIZE <= 0x7000, "NS data source bounds");
_Static_assert(BW_NS_IMAGE_SIZE == BW_NS_DATA_SOURCE_OFFSET + BW_NS_DATA_SOURCE_SIZE, "NS flat image size mismatch");
static inline bool bw_ns_candidate_code_matches(const uint8_t *actual) {
    if(memcmp(actual,bw_ns_image,BW_NS_CODE_SOURCE_SIZE)!=0)return false;
    for(size_t i=BW_NS_CODE_SOURCE_SIZE;i<0x10000u;++i)if(actual[i]!=0u)return false;
    return true;
}
static inline bool bw_ns_candidate_initial_matches(const uint8_t *actual) {
    if(!bw_ns_candidate_code_matches(actual))return false;
    for(size_t i=0x10000u;i<BW_NS_DATA_SOURCE_OFFSET;++i)if(actual[i]!=0u)return false;
    return memcmp(actual+BW_NS_DATA_SOURCE_OFFSET,bw_ns_initial_data,BW_NS_DATA_SOURCE_SIZE)==0;
}
#endif
