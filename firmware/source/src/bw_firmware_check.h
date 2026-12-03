#ifndef BW_FIRMWARE_CHECK_H
#define BW_FIRMWARE_CHECK_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    char hash_hex[65];
    uint32_t bytes;
    bool text_matches, ns_matches, passed;
} bw_fw_report;
/* Local corruption check and external-comparison fingerprint, NOT attestation.
 * An unsigned replacement firmware can falsify this report. OTP/secure boot
 * status must be shown separately. Contains no wallet data. */
bool bw_firmware_check_run(bw_fw_report *report);
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
/* Bounds only, before any NS source copy; never a ROM authentication claim. */
bool bw_firmware_candidate_sources_ok(void);
bool bw_firmware_candidate_prepare(void);
#endif
#endif
