/* Bitcoin-only dispatcher adapted from ../hasher.c (Saleem Rashid, MIT;
 * see ../LICENSE). All hash primitives are unchanged upstream implementations.
 * Unsupported algorithms abort, never silently fall back. This keeps unused
 * altcoin hash tables out of the tightly bounded Secure RAM copy_to_ram image.
 * Do NOT also compile ../hasher.c. */
#include "hasher.h"
#include "memzero.h"
#include "ripemd160.h"
#include "fault_handler.h"
#include <stdlib.h>

static void supported(HasherType type) {
    if (type != HASHER_SHA2 && type != HASHER_SHA2D && type != HASHER_SHA2_RIPEMD) {
        tc_fault_handler("Unsupported Bitcoin hasher");
        abort();
    }
}
void hasher_InitParam(Hasher *h, HasherType type, const void *param, uint32_t size) {
    supported(type);
    h->type = type; h->param = param; h->param_size = size;
    sha256_Init(&h->ctx.sha2);
}
void hasher_Init(Hasher *h, HasherType type) { hasher_InitParam(h, type, NULL, 0); }
void hasher_Reset(Hasher *h) { hasher_InitParam(h, h->type, h->param, h->param_size); }
void hasher_Update(Hasher *h, const uint8_t *data, size_t size) {
    supported(h->type); sha256_Update(&h->ctx.sha2, data, size);
}
void hasher_Final(Hasher *h, uint8_t hash[HASHER_DIGEST_LENGTH]) {
    supported(h->type);
    HasherType type = h->type;
    sha256_Final(&h->ctx.sha2, hash);
    if (type == HASHER_SHA2D) sha256_Raw(hash, 32, hash);
    if (type == HASHER_SHA2_RIPEMD) ripemd160(hash, 32, hash);
    memzero(h, sizeof(*h));
}
void hasher_Raw(HasherType type, const uint8_t *data, size_t size, uint8_t hash[HASHER_DIGEST_LENGTH]) {
    Hasher h = {0};
    hasher_Init(&h, type); hasher_Update(&h, data, size); hasher_Final(&h, hash);
}
