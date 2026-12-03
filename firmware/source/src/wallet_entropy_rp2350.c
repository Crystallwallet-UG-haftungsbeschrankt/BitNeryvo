#include "wallet_entropy_rp2350.h"
#include "sha2.h"
#if defined(BWT_ENTROPY_RP2350_HOST_TEST)
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#error "Entropy MMIO mocks must never be built for hardware"
#endif
#include "../tests/entropy_rp2350_fake.h"
#define TRNG_WRITE(field,value) entropy_test_write(#field,(value))
#define TRNG_EHR(i) entropy_test_ehr(i)
#else
#include "pico.h"
#include "hardware/resets.h"
#include "hardware/timer.h"
#include "hardware/structs/trng.h"
#define TRNG_WRITE(field,value) (trng_hw->field=(value))
#define TRNG_EHR(i) (trng_hw->ehr_data[(i)])
#endif
#include <string.h>

#if !defined(BWT_TEST_ONLY) || BWT_TEST_ONLY != 1
#error "TRNG adapter is restricted to the development build"
#endif
/* Datasheet 12.12.2: chain 0/1, sample100 gives slower generation and fewer
 * failures than20-25; it is not a characterization/certification of this board.
 * 12.12.4 permits rare very long runs: a timeout is failure, never weak fallback. */
#define SAMPLE_CYCLES 100u
#define BLOCK_TIMEOUT_US 500000u
#define MAX_POLLS 2000000u
#define HEALTH_ERRORS (TRNG_RNG_ISR_VN_ERR_BITS | TRNG_RNG_ISR_CRNGT_ERR_BITS | TRNG_RNG_ISR_AUTOCORR_ERR_BITS)
static bool initialized, failed, active, previous_valid;
static uint8_t previous_digest[32];

static bool stop_source(void) {
    TRNG_WRITE(rnd_source_enable,0u);
    return trng_hw->rnd_source_enable==0u;
}

static bool configuration_ok(void) {
    return (resets_hw->reset & RESETS_RESET_TRNG_BITS)==0u &&
           (resets_hw->reset_done & RESETS_RESET_TRNG_BITS)!=0u &&
           trng_hw->trng_config==0u && trng_hw->sample_cnt1==SAMPLE_CYCLES &&
           trng_hw->trng_debug_control==0u && trng_hw->rng_debug_en_input==0u &&
           trng_hw->rng_imr==TRNG_RNG_IMR_BITS;
}
static bw_entropy_result start_once(void) {
    if (initialized) return configuration_ok()?BW_ENTROPY_OK:BW_ENTROPY_CONFIG;
    reset_block_mask(RESETS_RESET_TRNG_BITS);
    unreset_block_mask(RESETS_RESET_TRNG_BITS);
    uint32_t start=time_us_32();
    unsigned polls=0u;
    while (!(resets_hw->reset_done & RESETS_RESET_TRNG_BITS)) {
        if (++polls>=MAX_POLLS || (uint32_t)(time_us_32()-start)>=BLOCK_TIMEOUT_US)
            return BW_ENTROPY_TIMEOUT;
    }
    if (!stop_source()) return BW_ENTROPY_CONFIG;
    TRNG_WRITE(rng_imr,TRNG_RNG_IMR_BITS);
    TRNG_WRITE(trng_config,0u);
    TRNG_WRITE(sample_cnt1,SAMPLE_CYCLES);
    TRNG_WRITE(trng_debug_control,0u);
    TRNG_WRITE(rng_debug_en_input,0u);
    TRNG_WRITE(rst_bits_counter,0u);
    initialized=true;
    return configuration_ok()?BW_ENTROPY_OK:BW_ENTROPY_CONFIG;
}
static bw_entropy_result read_block(void *ctx,uint8_t out[24],uint32_t *status) {
    (void)ctx;
    bw_entropy_result result=BW_ENTROPY_CONFIG;
    uint8_t digest[32]={0};
    bw_entropy_clear(out,24u);
    if (!configuration_ok()) goto done;
    *status=trng_hw->rng_isr;
    if (*status & HEALTH_ERRORS) {result=BW_ENTROPY_HW_HEALTH;goto done;}
    /* Stop before resetting the collected-bit counter (documented prerequisite).
     * Never clear health failures or reset/retry a failed source. */
    if (!stop_source()) goto done;
    TRNG_WRITE(rst_bits_counter,0u);
    TRNG_WRITE(rng_icr,TRNG_RNG_ICR_EHR_VALID_BITS);
    if (trng_hw->trng_valid & TRNG_TRNG_VALID_EHR_VALID_BITS) goto done;
    TRNG_WRITE(rnd_source_enable,TRNG_RND_SOURCE_ENABLE_RND_SRC_EN_BITS);
    uint32_t start=time_us_32();
    for (unsigned polls=0u;polls<MAX_POLLS;++polls) {
        if (!configuration_ok() || trng_hw->rnd_source_enable!=1u) goto done;
        *status=trng_hw->rng_isr;
        if (*status & HEALTH_ERRORS) {result=BW_ENTROPY_HW_HEALTH;goto done;}
        if ((*status & TRNG_RNG_ISR_EHR_VALID_BITS) &&
            (trng_hw->trng_valid & TRNG_TRNG_VALID_EHR_VALID_BITS)) {
            /* Reading EHR[5] clears all results. Read each register exactly
             * once in order; never duplicate the last read as a status test. */
            for (unsigned i=0u;i<6u;++i) {
                uint32_t word=TRNG_EHR(i);
                for (unsigned j=0u;j<4u;++j) out[i*4u+j]=(uint8_t)(word>>(8u*j));
            }
            /* EHR[5] may start another sampling round. Stop and verify before
             * the final health check and hashing, not after conditioning. */
            if (!stop_source()) goto done;
            *status=trng_hw->rng_isr;
            if (*status & HEALTH_ERRORS) {result=BW_ENTROPY_HW_HEALTH;goto done;}
            if (!configuration_ok()) goto done;
            /* Retain a digest, not previous raw entropy, across requests. */
            sha256_Raw(out,24u,digest);
            if (previous_valid && memcmp(digest,previous_digest,32u)==0) {
                result=BW_ENTROPY_REPEAT;goto done;
            }
            memcpy(previous_digest,digest,32u);
            previous_valid=true;
            result=BW_ENTROPY_OK;
            goto done;
        }
        if ((uint32_t)(time_us_32()-start)>=BLOCK_TIMEOUT_US) break;
    }
    result=BW_ENTROPY_TIMEOUT;
done:
    if ((resets_hw->reset & RESETS_RESET_TRNG_BITS)==0u) {
        if (!stop_source() && result==BW_ENTROPY_OK) result=BW_ENTROPY_CONFIG;
        if (result==BW_ENTROPY_OK) {
            *status=trng_hw->rng_isr;
            if (*status & HEALTH_ERRORS) result=BW_ENTROPY_HW_HEALTH;
            else if (!configuration_ok()) result=BW_ENTROPY_CONFIG;
        }
    } else if (result==BW_ENTROPY_OK) result=BW_ENTROPY_CONFIG;
    bw_entropy_clear(digest,sizeof digest);
    if (result!=BW_ENTROPY_OK) bw_entropy_clear(out,24u);
    return result;
}
static bw_entropy_result collect_internal(uint8_t out[32],bw_entropy_diag *diag,
                                          bw_entropy_metrics *metrics) {
    bw_entropy_clear(out,32u);
    if (diag) {diag->blocks=0u;diag->hardware_status=0u;diag->result=BW_ENTROPY_FAILED;}
    if ((!out && !metrics) || failed || active || get_core_num()!=0u || pico_processor_state_is_nonsecure())
        return BW_ENTROPY_FAILED;
    active=true;
    bw_entropy_result result=start_once();
    if (result==BW_ENTROPY_OK) result=metrics?
        bw_entropy_hardware_measure(read_block,NULL,diag,metrics):
        bw_entropy_hardware_collect(read_block,NULL,out,diag);
    if (initialized && (resets_hw->reset & RESETS_RESET_TRNG_BITS)==0u) {
        bool stopped=stop_source();
        if (result==BW_ENTROPY_OK) {
            uint32_t status=trng_hw->rng_isr;
            if (diag) diag->hardware_status=status;
            if (!stopped || !configuration_ok()) result=BW_ENTROPY_CONFIG;
            else if (status & HEALTH_ERRORS) result=BW_ENTROPY_HW_HEALTH;
        }
    } else if (result==BW_ENTROPY_OK) result=BW_ENTROPY_CONFIG;
    if (result!=BW_ENTROPY_OK) {
        failed=true;
        bw_entropy_clear(out,32u);
        bw_entropy_clear(previous_digest,sizeof previous_digest);
    }
    active=false;
    if (diag) diag->result=result;
    return result;
}
bw_entropy_result bw_entropy_rp2350_collect(uint8_t out[32],bw_entropy_diag *diag) {
    return collect_internal(out,diag,NULL);
}
bw_entropy_result bw_entropy_rp2350_measure(bw_entropy_metrics *metrics,
                                          bw_entropy_diag *diag) {
    if(!metrics) {
        if(diag){diag->result=BW_ENTROPY_BAD_INPUT;diag->blocks=0u;diag->hardware_status=0u;}
        return BW_ENTROPY_BAD_INPUT;
    }
    return collect_internal(NULL,diag,metrics);
}
