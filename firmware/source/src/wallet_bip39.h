#ifndef BWT_WALLET_BIP39_H
#define BWT_WALLET_BIP39_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BWT_BIP39_MNEMONIC_CAPACITY 216u
#define BWT_BIP39_ENTROPY_CAPACITY 32u

/* Test-lab building block, NOT a secure-boundary or real-wallet authorization.
 * Only English 12/18/24 words (16/24/32 entropy bytes); no RNG, no passphrase
 * or seed API. ASCII lowercase, one space between words, no embedded NUL.
 * Lengths exclude NUL. Input/output buffers MUST NOT overlap and must have
 * their declared capacities. Calls MUST be serialized (upstream static buffer).
 * Caller owns and must erase input and successful output after use.
 * Output buffers are erased on failure. No UI/USB path may accept real secrets
 * until the secure boundary, vault and boot gates are implemented/reviewed. */
bool bwt_bip39_from_entropy(const uint8_t *entropy, size_t entropy_len,
                            char *mnemonic, size_t mnemonic_capacity);
bool bwt_bip39_recover(const char *mnemonic, size_t mnemonic_len,
                       uint8_t *entropy, size_t entropy_capacity,
                       size_t *entropy_len);
bool bwt_bip39_validate(const char *mnemonic, size_t mnemonic_len);
void bwt_bip39_clear(void *buffer, size_t length);

#endif
