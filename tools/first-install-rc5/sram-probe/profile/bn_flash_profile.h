/* SPDX-License-Identifier: Apache-2.0
 * Bounded, manufacturer-independent JESD216 profile for the existing RP2350
 * 03/02/20/05 ROM path. No flash/OTP programming API. */
#ifndef BN_FLASH_PROFILE_H
#define BN_FLASH_PROFILE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BN_SFDP_MAX_HEADERS 16u
#define BN_SFDP_MAX_BFPT_BYTES 80u
#define BN_SFDP_MAX_SMPT_BYTES 68u
#define BN_SFDP_MAX_READ 128u
#define BN_FLASH_WATCHDOG_US UINT32_C(2000000)
/* Preserve >=100ms for entry, ROM bus transfers, XIP restore and readback.
 * This is a conservative software budget, not measured execution overhead. */
#define BN_FLASH_OPERATION_BUDGET_US UINT32_C(1900000)

typedef enum {
    BN_SFDP_OK=0, BN_SFDP_BAD_ARGUMENT, BN_SFDP_IO,
    BN_SFDP_HEADER, BN_SFDP_PARAMETER, BN_SFDP_BOUNDS,
    BN_SFDP_CAPACITY, BN_SFDP_ADDRESS_UNSUPPORTED,
    BN_SFDP_ADDRESS_STATE_UNPROVEN, BN_SFDP_ERASE,
    BN_SFDP_PAGE_SIZE, BN_SFDP_TIMING_MISSING, BN_SFDP_TIMING,
    BN_SFDP_POLLING, BN_SFDP_TOPOLOGY
} bn_sfdp_status;

/* All arrays contain original little-endian wire bytes. Only the indicated
 * header/table lengths are meaningful; unused bytes are zeroed by collect. */
typedef struct {
    uint8_t header[8];
    uint8_t parameter_headers[128];
    uint8_t bfpt[80];
    uint8_t smpt[68];
    uint8_t header_count;
    uint8_t bfpt_bytes;
    uint8_t smpt_bytes;
    uint8_t reserved;
} bn_sfdp_capture;

typedef struct {
    uint32_t capacity_bytes;
    uint32_t page_bytes;
    uint32_t sector_bytes;
    uint32_t program_max_us;
    uint32_t erase_max_us;
    uint32_t watchdog_us;
    uint8_t erase_type; /* 1..4, exact original BFPT erase-type index */
    uint8_t address_bytes;
    uint8_t used_historical_missing_fields; /* 0=none,1=historicalXMC,2=measuredPuya */
    uint8_t has_static_sector_map;
} bn_flash_profile;

typedef bool (*bn_sfdp_read_fn)(void *context,uint32_t sfdp_address,
                              uint8_t *output,size_t length);

/* At most four 5A reads: header8, headers<=128, BFPT<=80, SMPT<=68.
 * SFDP addresses are NOT normal flash-array addresses. No fixed 512-byte dump
 * assumption: standards-defined parameter pointers can exceed that boundary. */
bn_sfdp_status bn_sfdp_collect(bn_sfdp_read_fn read,void *context,bn_sfdp_capture *out);

/* Output is cleared on every failure. No manufacturer allowlist. JEDEC is used
 * only for explicit historical204018 / exact measured852018 fallbacks for ABSENT DW10/11 fields;
 * contradictory present fields always fail. 3/4-byte switchable devices return
 * ADDRESS_STATE_UNPROVEN because ROM exit-XIP does not issue EX4B. */
bn_sfdp_status bn_sfdp_validate(const bn_sfdp_capture *capture,uint32_t jedec,
                              bn_flash_profile *out);

/* Device adapter, compiled separately with the official RP2350 SDK. Caller
 * MUST hold existing Secure-core0/IRQ-off/core1-off/DMA-idle/live-watchdog
 * guards and initialize pads/XIP as required by hardware_flash for no_flash.
 * Only fixed 5A+3 address bytes+8 dummy clocks; no arbitrary opcode API. */
bool bn_sfdp_rp2350_read(void *context,uint32_t sfdp_address,uint8_t *out,size_t length);
#endif
