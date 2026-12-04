#ifndef BW_WALLET_VAULT_RP2350_H
#define BW_WALLET_VAULT_RP2350_H
#include "wallet_vault.h"
#define BW_VAULT_FLASH_BYTES UINT32_C(0x01000000)
#if defined(BWT_R5_AB) && BWT_R5_AB
#include "r5_layout.h"
#define BW_VAULT_SLOT0_OFFSET BW_R5_VAULT_OFFSET
#define BW_VAULT_SLOT1_OFFSET (BW_R5_VAULT_OFFSET + UINT32_C(0x1000))
bool bw_vault_rp2350_update_layout_ok(void);
#include "attempt_lock/bw_attempt.h"
bool bw_vault_rp2350_attempt_io(bw_attempt_io *out);
#else
#define BW_VAULT_SLOT0_OFFSET UINT32_C(0x00ffe000)
#define BW_VAULT_SLOT1_OFFSET UINT32_C(0x00fff000)
#endif
typedef enum {
    BW_VAULT_HW_NONE=0, BW_VAULT_HW_CONTEXT, BW_VAULT_HW_BOUNDARY,
    BW_VAULT_HW_IDENTITY, BW_VAULT_HW_FIRMWARE, BW_VAULT_HW_WATCHDOG,
    BW_VAULT_HW_READBACK, BW_VAULT_HW_ENTROPY, BW_VAULT_HW_DISABLED
} bw_vault_hw_error;
/* First failed guard comparison; diagnostic only, never authorizes access.
 * Actual/expected are masked register values, or 0/1 for boolean APIs.
 * VTOR_MIN means actual >= expected; VTOR_LIMIT means actual < expected.
 * All other codes use equality. Preserved through disable/fault until reset. */
typedef enum {
    BW_VAULT_GUARD_NONE=0,
    BW_VAULT_GUARD_SECURE=1, BW_VAULT_GUARD_IPSR, BW_VAULT_GUARD_CONTROL,
    BW_VAULT_GUARD_CORE, BW_VAULT_GUARD_CORE1_OFF, BW_VAULT_GUARD_CORE1_DONE,
    BW_VAULT_GUARD_BOOTRAM_OFF, BW_VAULT_GUARD_BOOTRAM_DONE,
    BW_VAULT_GUARD_RESET, BW_VAULT_GUARD_RESET_DONE,
    BW_VAULT_GUARD_NMI0, BW_VAULT_GUARD_NMI1, BW_VAULT_GUARD_NMI_PENDING,
    BW_VAULT_GUARD_VTOR_MIN, BW_VAULT_GUARD_VTOR_LIMIT,
    BW_VAULT_GUARD_ATRANS0, BW_VAULT_GUARD_ATRANS1,
    BW_VAULT_GUARD_ATRANS2, BW_VAULT_GUARD_ATRANS3,
    BW_VAULT_GUARD_ROM, BW_VAULT_GUARD_XIP_MAIN, BW_VAULT_GUARD_XIP_CTRL,
    BW_VAULT_GUARD_XIP_QMI, BW_VAULT_GUARD_XIP_AUX, BW_VAULT_GUARD_PADS_QSPI,
    BW_VAULT_GUARD_WATCHDOG_ACCESS, BW_VAULT_GUARD_TICKS_ACCESS, BW_VAULT_GUARD_PSM_ACCESS,
    BW_VAULT_GUARD_USB_ACTIVE=0x40, BW_VAULT_GUARD_WATCHDOG_ENABLED,
    BW_VAULT_GUARD_BOUNDARY
} bw_vault_guard_code;
typedef struct {
    bool ready,failed;
    bw_vault_hw_error error;
    uint32_t jedec_id;
    uint32_t guard_code,guard_actual,guard_expected;
} bw_vault_hw_report;
/* Only the dedicated DEV/testnet copy_to_ram build. Core0 Secure privileged
 * Thread context, serialized with UI/session and with USB canceled/reset.
 * init performs read-only chip identity, JEDEC and bounded SFDP commands (temporarily exits XIP),
 * but never erases/programs flash. Requires an explicitly enrolled chip, A4/ROM4,
 * and in production the resident three-partition release layout and permissions,
 * validated SFDP 24-bit/256B PP02/4KiB SE20/RDSR05-WIP0 command profile,
 * no CS1 and exact 16MiB layout. Unknown/incompatible capabilities fail closed.
 * This is not a claim that every chip from any manufacturer is compatible.
 * Vault writes stay within its two configured4KiB sectors. The NEW factory
 * A/B profile additionally exposes the separate0x00ffb000/0x00ffc000 attempt
 * sectors through the indexed Secure-only wrapper; Legacy has no such wrapper.
 * Caller must reserve these regions and verify the new factory allocation.
 * No OTP/lockbits/flash status-register writes. No production security claim.
 * IRQ-disabled SDK operations use a verified running 1MHz hardware watchdog;
 * 2s expiration is whole-chip fail-stop reset, NOT rollback or timed cancellation.
 * Requires watchdog otherwise disabled/exclusively owned; boot clock12MHz XOSC.
 * Runtime hardware behavior still requires independent on-board validation. */
bool bw_vault_rp2350_init(bw_vault_io *out);
void bw_vault_rp2350_disable(void); /* Sticky until reboot; wipes page staging. */
bw_vault_hw_report bw_vault_rp2350_report(void);
#endif
