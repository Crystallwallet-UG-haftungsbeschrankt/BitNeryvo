#include "wallet_entropy.h"
#include "wallet_entropy_metrics.h"
#include "sha2.h"
#include <string.h>

void bw_entropy_clear(void *memory,size_t len) {
    volatile uint8_t *p=(volatile uint8_t *)memory;
    if (p) while (len--) *p++=0u;
}
static bool constant_bytes(const uint8_t *p,size_t len) {
    uint8_t difference=0u;
    for (size_t i=1;i<len;++i) difference|=(uint8_t)(p[i]^p[0]);
    return difference==0u;
}
/* Acquisition and health checks are shared; only the explicit collect API
 * below can produce a conditioned value. Diagnostic measurements have neither
 * a seed-output argument nor a conditioned-output temporary buffer. */
static bw_entropy_result acquire_checked(bw_entropy_read_block read_block,
    void *ctx,uint8_t raw[BW_ENTROPY_BLOCKS][BW_ENTROPY_EHR_BYTES],
    bw_entropy_diag *diag,bw_entropy_metrics *metrics) {
    bw_entropy_result result=BW_ENTROPY_BAD_INPUT;
    uint32_t status=0u, blocks=0u;
    if (!read_block) goto done;
    if(metrics && (!bw_entropy_metrics_valid(metrics) ||
        metrics->blocks>BW_ENTROPY_MEASUREMENT_BLOCKS-BW_ENTROPY_BLOCKS)) goto done;
    for (unsigned i=0;i<BW_ENTROPY_BLOCKS;++i) {
        result=read_block(ctx,raw[i],&status);
        if (result!=BW_ENTROPY_OK) goto done;
        if (constant_bytes(raw[i],BW_ENTROPY_EHR_BYTES)) {result=BW_ENTROPY_STUCK;goto done;}
        for (unsigned j=0;j<i;++j) {
            if (memcmp(raw[i],raw[j],BW_ENTROPY_EHR_BYTES)==0) {result=BW_ENTROPY_REPEAT;goto done;}
        }
        if(metrics && !bw_entropy_metrics_feed(metrics,raw[i])) {
            result=BW_ENTROPY_FAILED;goto done;
        }
        ++blocks;
    }
    result=BW_ENTROPY_OK;
done:
    if (diag) {diag->result=result;diag->blocks=blocks;diag->hardware_status=status;}
    return result;
}
bw_entropy_result bw_entropy_hardware_collect(bw_entropy_read_block read_block,
    void *ctx,uint8_t out[32],bw_entropy_diag *diag) {
    uint8_t raw[BW_ENTROPY_BLOCKS][BW_ENTROPY_EHR_BYTES]={{0}};
    SHA256_CTX hash;
    bw_entropy_clear(out,BW_ENTROPY_BYTES);
    bw_entropy_clear(&hash,sizeof hash);
    bw_entropy_result result=BW_ENTROPY_BAD_INPUT;
    if (!out) {
        if(diag){diag->result=result;diag->blocks=0u;diag->hardware_status=0u;}
    } else {
        result=acquire_checked(read_block,ctx,raw,diag,NULL);
        if(result==BW_ENTROPY_OK) {
            /* Conditioning, not an entropy estimate or a DRBG. */
            static const uint8_t domain[]="BitNeryvo/testnet/TRNG-EHR192x8/v1";
            sha256_Init(&hash);
            sha256_Update(&hash,domain,sizeof domain-1u);
            sha256_Update(&hash,(const uint8_t *)raw,sizeof raw);
            sha256_Final(&hash,out);
        }
    }
    bw_entropy_clear(raw,sizeof raw);
    bw_entropy_clear(&hash,sizeof hash);
    return result;
}
bw_entropy_result bw_entropy_hardware_measure(bw_entropy_read_block read_block,
    void *ctx,bw_entropy_diag *diag,bw_entropy_metrics *metrics) {
    uint8_t raw[BW_ENTROPY_BLOCKS][BW_ENTROPY_EHR_BYTES]={{0}};
    if(!metrics) {
        if(diag){diag->result=BW_ENTROPY_BAD_INPUT;diag->blocks=0u;diag->hardware_status=0u;}
        return BW_ENTROPY_BAD_INPUT;
    }
    bw_entropy_result result=acquire_checked(read_block,ctx,raw,diag,metrics);
    bw_entropy_clear(raw,sizeof raw);
    return result;
}
void bw_entropy_dice_init(bw_entropy_dice *dice) {
    if (!dice) return;
    bw_entropy_clear(dice,sizeof *dice);
    dice->initialized=true;
    dice->state=BW_ENTROPY_OK;
}
void bw_entropy_dice_clear(bw_entropy_dice *dice) {
    if (!dice) return;
    bw_entropy_clear(dice,sizeof *dice);
    dice->state=BW_ENTROPY_FAILED;
}
static bw_entropy_result dice_fail(bw_entropy_dice *dice,bw_entropy_result reason) {
    bw_entropy_dice_clear(dice);
    if (dice) dice->state=reason;
    return reason;
}
bw_entropy_result bw_entropy_dice_add(bw_entropy_dice *dice,uint8_t face) {
    if (!dice || !dice->initialized || dice->state!=BW_ENTROPY_OK) return BW_ENTROPY_FAILED;
    if (face<1u || face>6u || dice->count>=BW_ENTROPY_DICE_MAX)
        return dice_fail(dice,BW_ENTROPY_BAD_INPUT);
    dice->rolls[dice->count++]=face;
    return BW_ENTROPY_OK;
}
bw_entropy_result bw_entropy_dice_finalize(bw_entropy_dice *dice,
    const uint8_t *mix,size_t mix_len,uint8_t out[BW_ENTROPY_BYTES]) {
    SHA256_CTX hash;
    bw_entropy_clear(out,BW_ENTROPY_BYTES);
    bw_entropy_clear(&hash,sizeof hash);
    if (!out || !dice || !dice->initialized || dice->state!=BW_ENTROPY_OK)
        return dice_fail(dice,BW_ENTROPY_FAILED);
    if ((mix==NULL && mix_len!=0u) || (mix!=NULL && mix_len!=BW_ENTROPY_BYTES) ||
        dice->count>BW_ENTROPY_DICE_MAX) return dice_fail(dice,BW_ENTROPY_BAD_INPUT);
    if (dice->count<BW_ENTROPY_DICE_MIN) return BW_ENTROPY_INCOMPLETE;
    for (unsigned i=0;i<dice->count;++i)
        if (dice->rolls[i]<1u || dice->rolls[i]>6u) return dice_fail(dice,BW_ENTROPY_BAD_INPUT);
    /* Detect only a blatant stuck input, not fairness or sufficient entropy. */
    if (constant_bytes(dice->rolls,dice->count)) return dice_fail(dice,BW_ENTROPY_STUCK);
    static const uint8_t domain[]="BitNeryvo/testnet/d6-SHA256/v1";
    uint8_t header[3]={(uint8_t)(dice->count>>8),(uint8_t)dice->count,(uint8_t)(mix!=NULL)};
    sha256_Init(&hash);
    sha256_Update(&hash,domain,sizeof domain-1u);
    sha256_Update(&hash,header,sizeof header);
    sha256_Update(&hash,dice->rolls,dice->count);
    if (mix) sha256_Update(&hash,mix,BW_ENTROPY_BYTES);
    sha256_Final(&hash,out);
    bw_entropy_clear(&hash,sizeof hash);
    bw_entropy_clear(header,sizeof header);
    bw_entropy_dice_clear(dice);
    dice->state=BW_ENTROPY_CONSUMED;
    return BW_ENTROPY_OK;
}
