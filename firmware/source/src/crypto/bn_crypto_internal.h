#ifndef BN_CRYPTO_INTERNAL_H
#define BN_CRYPTO_INTERNAL_H
#include <stddef.h>
#include <stdint.h>
static inline int bn_valid_bytes(const void *p, size_t n) { return p!=NULL || n==0; }
/* Parameterized limit keeps the same checked contract on 32/64-bit size_t
 * without comparisons that trigger -Wtype-limits on the 32-bit target. */
static inline int bn_length_within(size_t n,uint64_t limit) { return (uint64_t)n<=limit; }
static inline int bn_ranges_overlap(const void *a,size_t an,const void *b,size_t bn) {
    if (an==0 || bn==0) return 0;
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=y ? y-x<an : x-y<bn;
}
static inline uint32_t bn_get_be32(const uint8_t *p) {
    return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3];
}
static inline uint64_t bn_get_be64(const uint8_t *p) { return (uint64_t)bn_get_be32(p)<<32 | bn_get_be32(p+4); }
static inline void bn_put_be32(uint8_t *p,uint32_t x) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(x>>(24U-i*8U));
}
static inline void bn_put_be64(uint8_t *p,uint64_t x) {
    for (unsigned i=0;i<8;++i) p[i]=(uint8_t)(x>>(56U-i*8U));
}
#endif
