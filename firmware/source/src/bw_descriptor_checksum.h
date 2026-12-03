#ifndef BW_DESCRIPTOR_CHECKSUM_H
#define BW_DESCRIPTOR_CHECKSUM_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* BIP380 descriptor checksum, translated from its reference algorithm.
 * This is an error-detection code, not a cryptographic primitive. */
static inline uint64_t descriptor_step(uint64_t c, unsigned value) {
    static const uint64_t generator[5] = {
        UINT64_C(0xf5dee51989), UINT64_C(0xa9fdca3312), UINT64_C(0x1bab10e32d),
        UINT64_C(0x3706b1677a), UINT64_C(0x644d626ffd)};
    unsigned top = (unsigned)(c >> 35);
    c = ((c & UINT64_C(0x7ffffffff)) << 5) ^ value;
    for (unsigned i = 0; i < 5; ++i) if ((top >> i) & 1u) c ^= generator[i];
    return c;
}

static inline bool descriptor_finish(char *text, size_t capacity) {
    static const char input[] =
        "0123456789()[],'/*abcdefgh@:$%{}"
        "IJKLMNOPQRSTUVWXYZ&+-.;<=>?!^_|~"
        "ijklmnopqrstuvwxyzABCDEFGH`#\"\\ ";
    static const char output[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";
    const size_t length = strlen(text);
    if (length + 10u > capacity) return false;
    uint64_t c = 1;
    unsigned cls = 0, count = 0;
    for (size_t i = 0; i < length; ++i) {
        const char *pos = strchr(input, text[i]);
        if (pos == NULL) return false;
        unsigned p = (unsigned)(pos - input);
        c = descriptor_step(c, p & 31u);
        cls = cls * 3u + (p >> 5);
        if (++count == 3u) { c = descriptor_step(c, cls); cls = count = 0; }
    }
    if (count) c = descriptor_step(c, cls);
    for (unsigned i = 0; i < 8; ++i) c = descriptor_step(c, 0);
    c ^= 1;
    text[length] = '#';
    for (unsigned i = 0; i < 8; ++i)
        text[length + 1u + i] = output[(c >> (5u * (7u-i))) & 31u];
    text[length + 9u] = 0;
    return true;
}

#endif
