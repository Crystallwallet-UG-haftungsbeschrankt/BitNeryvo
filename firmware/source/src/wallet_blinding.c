/* Vetted HMAC-DRBG is used ONLY for ECC coordinate blinding, never for a seed.
 * Seed generation has an independent direct entropy-collection path. */
#include "wallet_blinding.h"
#include "wallet_hd.h"
#include "wallet_entropy_rp2350.h"
#include "hmac_drbg.h"
#include "memzero.h"
#include <string.h>

static HMAC_DRBG_CTX blinding;
static bool ready, active;
static size_t generated;
void bw_wallet_blinding_clear(void) {
    memzero(&blinding,sizeof blinding);
    ready=false;
    generated=0;
}
bool bwt_hd_platform_random(uint8_t *out,size_t length) {
    if (!out || !length || length>1024u || active) return false;
    memzero(out,length);
    active=true;
    bool ok=false;
    if (!ready || generated>1048576u-length) {
        uint8_t entropy[32]={0},nonce[32]={0};
        bw_wallet_blinding_clear();
        bool healthy=bw_entropy_rp2350_collect(entropy,NULL)==BW_ENTROPY_OK &&
                     bw_entropy_rp2350_collect(nonce,NULL)==BW_ENTROPY_OK;
        if (healthy) {
            hmac_drbg_init(&blinding,entropy,sizeof entropy,nonce,16u);
            ready=true;
        }
        memzero(entropy,sizeof entropy);
        memzero(nonce,sizeof nonce);
        if (!ready) goto done;
    }
    hmac_drbg_generate(&blinding,out,length);
    generated+=length;
    ok=true;
done:
    if (!ok) {memzero(out,length);bw_wallet_blinding_clear();}
    active=false;
    return ok;
}
