#ifndef BW_TZ_PROBE_H
#define BW_TZ_PROBE_H

#include <stdbool.h>
#include <stdint.h>

/* Bring-up only: unsigned RAM image, no keys, no signing service, no NS USB.
 * Call init once on core 0, from privileged Secure Thread mode.
 * Keep DMA/PIO/core 1 unused after init. Do not use the normal multicore API.
 */
#define BW_TZ_BENIGN_RESULT UINT32_C(0x5a)
bool bw_tz_init(void);
uint32_t bw_tz_benign_probe(void);
void bw_tz_attack_probe(void);

/* Live register validation, not a hardware certification. */
bool bw_tz_readback_ok(void);

/* Hexadecimal diagnostic stages; retained at the last operation reached.
 * Public test metadata only. No printf, transport or fault-stack dereference.
 */
enum bw_tz_stage {
    BW_TZ_STAGE_INIT = 0x10, BW_TZ_STAGE_MASTERS = 0x20,
    BW_TZ_STAGE_ACCESS = 0x30, BW_TZ_STAGE_SAU = 0x40,
    BW_TZ_STAGE_MPU = 0x50, BW_TZ_STAGE_IRQ = 0x60,
    BW_TZ_STAGE_STACK = 0x70, BW_TZ_STAGE_ENABLE = 0x80,
    BW_TZ_STAGE_INIT_OK = 0x90,
    BW_TZ_STAGE_READBACK = 0x100, BW_TZ_STAGE_READBACK_BUS = 0x110,
    BW_TZ_STAGE_READBACK_SAU = 0x120, BW_TZ_STAGE_READBACK_MPU = 0x130,
    BW_TZ_STAGE_READBACK_IRQ = 0x140, BW_TZ_STAGE_READBACK_TTA = 0x150,
    BW_TZ_STAGE_READBACK_OK = 0x1ff,
    BW_TZ_STAGE_BENIGN_CHECK = 0x200, BW_TZ_STAGE_BENIGN_CODE = 0x210,
    BW_TZ_STAGE_BENIGN_CALL = 0x220, BW_TZ_STAGE_BENIGN_RETURN = 0x230,
    BW_TZ_STAGE_BENIGN_OK = 0x2ff,
    BW_TZ_STAGE_ATTACK_CHECK = 0x300, BW_TZ_STAGE_ATTACK_CALL = 0x310,
    BW_TZ_STAGE_ATTACK_RETURN = 0x320
};
enum bw_tz_error {
    BW_TZ_ERROR_NONE = 0,
    BW_TZ_ERROR_CONTEXT = 1, BW_TZ_ERROR_LAYOUT = 2,
    BW_TZ_ERROR_ALREADY_LOCKED = 3, BW_TZ_ERROR_SAU_COUNT = 4,
    BW_TZ_ERROR_MPU_COUNT = 5, BW_TZ_ERROR_NOT_INITIALIZED = 6,
    BW_TZ_ERROR_LOCK = 0x101, BW_TZ_ERROR_CORE_NS = 0x102,
    BW_TZ_ERROR_GPIO0 = 0x103, BW_TZ_ERROR_GPIO1 = 0x104,
    BW_TZ_ERROR_CORE_RESET = 0x105, BW_TZ_ERROR_CORE_DONE = 0x106,
    BW_TZ_ERROR_DMA_PIO_RESET = 0x107, BW_TZ_ERROR_SAU_CTRL = 0x108,
    BW_TZ_ERROR_FAULT_ENABLE = 0x109, BW_TZ_ERROR_AIRCR = 0x10a,
    BW_TZ_ERROR_MPU_CTRL = 0x301, BW_TZ_ERROR_MAIR0 = 0x302,
    BW_TZ_ERROR_MAIR1 = 0x303, BW_TZ_ERROR_SYSTICK = 0x304,
    BW_TZ_ERROR_NSACR = 0x305, BW_TZ_ERROR_SLEEP = 0x306,
    /* These bases are ORed with a register byte offset or region index. */
    BW_TZ_ERROR_BUS_BASE = 0x1000, BW_TZ_ERROR_SAU_BASE = 0x2000,
    BW_TZ_ERROR_MPU_RBAR_BASE = 0x3000, BW_TZ_ERROR_MPU_RLAR_BASE = 0x3100,
    BW_TZ_ERROR_IRQ_TARGET_BASE = 0x4000, BW_TZ_ERROR_IRQ_ENABLE_BASE = 0x4100,
    BW_TZ_ERROR_ATTRIBUTION = 0x5000,
    BW_TZ_ERROR_OPCODE_BENIGN = 0x6001, BW_TZ_ERROR_OPCODE_ATTACK = 0x6002,
    BW_TZ_ERROR_BENIGN_VALUE = 0x6003, BW_TZ_ERROR_NO_BENIGN = 0x6004,
    BW_TZ_ERROR_ATTACK_RETURN = 0x6005,
    BW_TZ_ERROR_SECUREFAULT = 0xf001
};
extern volatile uint32_t bw_tz_diag_stage;
extern volatile uint32_t bw_tz_diag_error;
extern volatile uint32_t bw_tz_diag_actual;
extern volatile uint32_t bw_tz_diag_expected;
extern volatile uint32_t bw_tz_diag_cpacr;
extern volatile uint32_t bw_tz_diag_fpccr;
extern volatile uint32_t bw_tz_diag_ns_msp;
extern volatile uint32_t bw_tz_diag_control;

/* Public test diagnostics only. An arbitrary fault is NOT a successful test.
 * attack_blocked is true only for an armed canary test with AUVIOL and valid
 * matching SFAR, after the benign cross-world call has returned successfully.
 */
extern volatile uint32_t bw_tz_last_sfsr;
extern volatile uint32_t bw_tz_last_sfar;
extern volatile bool bw_tz_attack_blocked;
extern volatile bool bw_tz_unexpected_return;

/* Application callback: exception context, must not return or wait for USB,
 * interrupts, DMA, locks held by interrupted code, or sleep timer callbacks.
 * Render an alarm synchronously if possible, then require a reset.
 */
void bw_security_fault(void);

#endif
