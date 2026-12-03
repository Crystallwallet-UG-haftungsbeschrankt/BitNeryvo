#ifndef BW_WALLET_TRIAL_CONFIRM_H
#define BW_WALLET_TRIAL_CONFIRM_H
#include <stdbool.h>
/* Once, after qualified board/platform/firmware/Vault-layout read-only startup,
 * before UI, external USB/BT, unlock or normal operations. No trial: true.
 * Authenticated trial challenge: validate health, overwrite with one-way ACK,
 * force normal watchdog reboot; NEVER returns into ordinary application.
 * Failure: false -> caller immediately invokes security fault. No OTP writes. */
bool bw_wallet_trial_confirm(void);
#endif
