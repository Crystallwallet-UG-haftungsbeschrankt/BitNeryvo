#ifndef BW_WALLET_ENTROPY_H
#define BW_WALLET_ENTROPY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Testnet development only. This module does not authorize seed creation,
 * host access, signing or export. Calls must be serialized by trusted UI.
 * Passing health checks is NOT a min-entropy estimate or RNG certification. */
#define BW_ENTROPY_BYTES 32u
#define BW_ENTROPY_EHR_BYTES 24u
#define BW_ENTROPY_BLOCKS 8u
#define BW_ENTROPY_DICE_MIN 100u
#define BW_ENTROPY_DICE_MAX 256u
typedef enum {
    BW_ENTROPY_OK=0, BW_ENTROPY_BAD_INPUT, BW_ENTROPY_INCOMPLETE,
    BW_ENTROPY_HW_HEALTH, BW_ENTROPY_TIMEOUT, BW_ENTROPY_CONFIG,
    BW_ENTROPY_STUCK, BW_ENTROPY_REPEAT, BW_ENTROPY_FAILED,
    BW_ENTROPY_CONSUMED
} bw_entropy_result;
typedef struct {
    bw_entropy_result result;
    uint32_t blocks, hardware_status;
} bw_entropy_diag;
typedef struct {
    uint8_t rolls[BW_ENTROPY_DICE_MAX];
    uint16_t count;
    bw_entropy_result state;
    bool initialized;
} bw_entropy_dice;

/* read_block returns one new 192-bit EHR block only after hardware tests and
 * configuration checks. Callback must have a bounded timeout and wipe output
 * on failure. No pointer here may refer to host/nonsecure memory. */
typedef bw_entropy_result (*bw_entropy_read_block)(void *ctx,
    uint8_t out[BW_ENTROPY_EHR_BYTES], uint32_t *hardware_status);
bw_entropy_result bw_entropy_hardware_collect(bw_entropy_read_block read_block,
    void *ctx,uint8_t out[BW_ENTROPY_BYTES],bw_entropy_diag *diag);
void bw_entropy_dice_init(bw_entropy_dice *dice);
bw_entropy_result bw_entropy_dice_add(bw_entropy_dice *dice,uint8_t face);
/* mix is either NULL with mix_len=0 (independent dice) or a separately healthy
 * 32-byte hardware result. Failure must not silently fall back to dice-only.
 * Successful finalize consumes/wipes rolls. Input/output must not overlap. */
bw_entropy_result bw_entropy_dice_finalize(bw_entropy_dice *dice,
    const uint8_t *mix,size_t mix_len,uint8_t out[BW_ENTROPY_BYTES]);
void bw_entropy_clear(void *memory,size_t len);
void bw_entropy_dice_clear(bw_entropy_dice *dice);
#endif
