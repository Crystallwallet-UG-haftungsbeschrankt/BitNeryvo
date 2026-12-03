#ifndef BW_CARD_EXPORT_H
#define BW_CARD_EXPORT_H
#include "wallet_hd.h"
typedef enum { BW_CARD_OK, BW_CARD_FAILED } bw_card_result;
typedef bool (*bw_card_authorized)(void);
bw_card_result bw_card_export(const bwt_hd_public *account, const char *packet,
                              size_t length, bw_card_authorized authorized, char directory[9]);
#endif
