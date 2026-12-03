/* Copyright (c) 2026 Crystallwallet UG (haftungsbeschraenkt) - TEDDYSOLUTIONS. */
#ifndef BW_WALLET_ENTROPY_METRICS_H
#define BW_WALLET_ENTROPY_METRICS_H
#include "wallet_entropy.h"
#include <string.h>

/* Aggregates of separate diagnostic EHR samples, not raw noise or an entropy
 * estimate. Register order 0..5, bytes little endian, bits LSB first. */
#define BW_ENTROPY_MEASUREMENT_BLOCKS 512u
typedef struct {
    uint32_t blocks, bits, ones, transitions, longest_run, current_run;
    uint8_t previous_bit;
    bool valid;
} bw_entropy_metrics;

static inline void bw_entropy_metrics_init(bw_entropy_metrics *m) {
    if (m) { memset(m,0,sizeof *m); m->valid=true; }
}
static inline bool bw_entropy_metrics_valid(const bw_entropy_metrics *m) {
    if (!m || !m->valid || m->blocks>BW_ENTROPY_MEASUREMENT_BLOCKS ||
        m->bits!=m->blocks*BW_ENTROPY_EHR_BYTES*8u || m->ones>m->bits ||
        m->previous_bit>1u) return false;
    if (m->bits==0u) return m->ones==0u && m->transitions==0u &&
        m->longest_run==0u && m->current_run==0u && m->previous_bit==0u;
    return m->transitions<m->bits && m->current_run>0u &&
        m->current_run<=m->longest_run && m->longest_run<=m->bits &&
        m->longest_run<=m->bits-m->transitions;
}
static inline bool bw_entropy_metrics_feed(bw_entropy_metrics *m,
                                           const uint8_t block[24]) {
    if (!block || !bw_entropy_metrics_valid(m) ||
        m->blocks>=BW_ENTROPY_MEASUREMENT_BLOCKS) {
        if(m)m->valid=false;
        return false;
    }
    for(unsigned j=0;j<BW_ENTROPY_EHR_BYTES;++j) {
        for(unsigned k=0;k<8u;++k) {
            uint8_t bit=(uint8_t)((block[j]>>k)&1u);
            if(m->bits && bit==m->previous_bit) ++m->current_run;
            else {
                if(m->bits)++m->transitions;
                m->current_run=1u;
            }
            if(m->current_run>m->longest_run)m->longest_run=m->current_run;
            m->previous_bit=bit;m->ones+=bit;++m->bits;
        }
    }
    ++m->blocks;
    return true;
}
/* Screen a full diagnostic window for gross bias, predictable alternation
 * and long stuck runs. These broad engineering limits apply to EHR output;
 * they are not noise-source qualification or an estimate of seed entropy. */
static inline bool bw_entropy_window_plausible(const bw_entropy_metrics *m) {
    if (!bw_entropy_metrics_valid(m) || m->blocks != BW_ENTROPY_MEASUREMENT_BLOCKS)
        return false;
    const uint32_t pairs = m->bits - 1u;
    return m->ones >= m->bits / 4u && m->ones <= 3u * m->bits / 4u &&
           4u * m->transitions >= pairs && 4u * m->transitions <= 3u * pairs &&
           m->longest_run <= 128u;
}

/* Empirical one-bit frequency, rounded to 0.01 percent. This is descriptive
 * sample arithmetic, not unpredictability, min-entropy or a physical guarantee.
 * False means absent/invalid data; callers must not display it as zero percent. */
static inline bool bw_entropy_metrics_ones_basis_points(const bw_entropy_metrics *m,
                                                       uint32_t *out) {
    if(!out || !bw_entropy_metrics_valid(m) || !m->bits)return false;
    *out=(m->ones*10000u+m->bits/2u)/m->bits;
    return true;
}
/* Descriptive EMPIRICAL MARGINAL min-entropy of the observed binary histogram:
 * -log2(max(ones,bits-ones)/bits), rounded to milli-bits per bit. Correlations,
 * prediction and physical noise are NOT measured. Deterministic 0101... yields
 * 1000 too; this number is never credited to a wallet seed or security gate.
 * Q47 normalized squaring extracts 40 fractional log2 bits without floating
 * point. The sample bound also bounds multiplication and accumulation. */
static inline bool bw_entropy_binary_histogram_min_entropy_millibits(
    uint32_t ones,uint32_t bits,uint32_t *out) {
    if(!out || !bits || bits>BW_ENTROPY_MEASUREMENT_BLOCKS*BW_ENTROPY_EHR_BYTES*8u ||
       ones>bits)return false;
    uint32_t majority=ones>bits-ones?ones:bits-ones;
    if(majority==bits){*out=0u;return true;}
    uint64_t normalized=(((uint64_t)majority<<47)/bits)<<1;
    uint64_t log_fraction=0u;
    for(unsigned i=0;i<40u;++i) {
        /* Exact floor(x*x/2^47) using 24-bit limbs; no 128-bit type needed.
         * Each product/sum is below 2^50, including normalization. */
        uint64_t high=normalized>>24,low=normalized&0xffffffu;
        normalized=(high*high<<1)+((2u*high*low+((low*low)>>24))>>23);
        if(normalized>=((uint64_t)1u<<48)) {
            normalized>>=1;
            log_fraction|=(uint64_t)1u<<(39u-i);
        }
    }
    *out=(uint32_t)(((((uint64_t)1u<<40)-log_fraction)*1000u+
                    ((uint64_t)1u<<39))>>40);
    return true;
}
static inline bool bw_entropy_metrics_min_entropy_millibits(
    const bw_entropy_metrics *m,uint32_t *out) {
    return bw_entropy_metrics_valid(m) &&
        bw_entropy_binary_histogram_min_entropy_millibits(m->ones,m->bits,out);
}
/* Same acquisition and health checks as collection, no software conditioning,
 * no output bytes and no global callback. Raw temporaries are wiped locally. */
bw_entropy_result bw_entropy_hardware_measure(bw_entropy_read_block reader,
    void *ctx,bw_entropy_diag *diag,bw_entropy_metrics *metrics);
#endif
