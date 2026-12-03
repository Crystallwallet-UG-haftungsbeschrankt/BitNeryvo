#include "wallet_bip39.h"

#include <stdlib.h>
#include <string.h>
#include "bip39.h"
#include "fault_handler.h"
#include "memzero.h"
#include "sha2.h"

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "BIP39 integration is restricted to the public-fixture security lab"
#endif
#if USE_BIP39_CACHE || USE_BIP32_CACHE
#error "Cryptographic caches must be disabled"
#endif

/* Upstream fault check must fail closed without logging mnemonic contents. */
void tc_fault_handler(const char *msg) {
    (void)msg;
    mnemonic_clear();
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO == 1
    extern void bw_security_fault(void);
    bw_security_fault();
#endif
    abort();
}

void bwt_bip39_clear(void *buffer, size_t length) {
    if (buffer != NULL && length != 0u) memzero(buffer, length);
}

static bool supported_entropy(size_t length) {
    return length == 16u || length == 24u || length == 32u;
}

bool bwt_bip39_from_entropy(const uint8_t *entropy, size_t entropy_len,
                            char *mnemonic, size_t mnemonic_capacity) {
    bool ok = false;
    bwt_bip39_clear(mnemonic, mnemonic_capacity);
    mnemonic_clear();
    if (entropy == NULL || mnemonic == NULL ||
        !supported_entropy(entropy_len) || mnemonic_capacity == 0u) goto done;
    const char *result = mnemonic_from_data(entropy, entropy_len);
    if (result == NULL) goto done;
    const size_t length = strlen(result);
    if (length >= mnemonic_capacity) goto done;
    memcpy(mnemonic, result, length + 1u);
    ok = true;
done:
    mnemonic_clear();
    return ok;
}

bool bwt_bip39_recover(const char *mnemonic, size_t mnemonic_len,
                       uint8_t *entropy, size_t entropy_capacity,
                       size_t *entropy_len) {
    bool ok = false;
    char text[BWT_BIP39_MNEMONIC_CAPACITY] = {0};
    uint8_t bits[33] = {0};
    uint8_t digest[32] = {0};
    size_t words = 1u;
    bwt_bip39_clear(entropy, entropy_capacity);
    if (entropy_len != NULL) *entropy_len = 0u;
    if (mnemonic == NULL || entropy == NULL || entropy_len == NULL ||
        mnemonic_len == 0u || mnemonic_len >= sizeof(text)) goto done;
    for (size_t i = 0; i < mnemonic_len; ++i) {
        const unsigned char ch = (unsigned char)mnemonic[i];
        if (ch == ' ') {
            if (i == 0u || i + 1u == mnemonic_len || mnemonic[i-1u] == ' ')
                goto done;
            ++words;
        } else if (ch < 'a' || ch > 'z') goto done;
    }
    if (words != 12u && words != 18u && words != 24u) goto done;
    const size_t bytes = words * 4u / 3u;
    if (entropy_capacity < bytes) goto done;
    memcpy(text, mnemonic, mnemonic_len);
    if (mnemonic_to_bits(text, bits) != words * BIP39_BITS_PER_WORD) goto done;
    /* Use the upstream parser and SHA-256, with an explicit cleanup path.
     * Upstream mnemonic_check leaves its local bits buffer uncleared. */
    sha256_Raw(bits, bytes, digest);
    const uint8_t mask = (uint8_t)(0xffu << (8u - bytes / 4u));
    if ((bits[bytes] & mask) != (digest[0] & mask)) goto done;
    memcpy(entropy, bits, bytes);
    *entropy_len = bytes;
    ok = true;
done:
    memzero(text, sizeof(text));
    memzero(bits, sizeof(bits));
    memzero(digest, sizeof(digest));
    return ok;
}

bool bwt_bip39_validate(const char *mnemonic, size_t mnemonic_len) {
    uint8_t entropy[BWT_BIP39_ENTROPY_CAPACITY] = {0};
    size_t entropy_len = 0u;
    const bool ok = bwt_bip39_recover(mnemonic, mnemonic_len, entropy,
                                     sizeof(entropy), &entropy_len);
    memzero(entropy, sizeof(entropy));
    return ok;
}
