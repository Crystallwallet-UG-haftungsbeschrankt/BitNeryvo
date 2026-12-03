#ifndef BW_WALLET_PLATFORM_H
#define BW_WALLET_PLATFORM_H
#include "wallet_core.h"
bool bw_wallet_platform_boot_check(bw_wallet_boot *boot);
bool bw_wallet_platform_boundary_ok(void);
#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
bool bw_wallet_candidate_vectors_ok(void);
#endif
#endif
