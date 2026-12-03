#ifndef BW_SPARROW_FILES_H
#define BW_SPARROW_FILES_H
#include <stdbool.h>
#include <stddef.h>
#include "wallet_hd.h"

/* Internal synchronous callback. The caller supplies only the authenticated
 * public account and the packet already released by the one-shot UI gate. */
typedef bool (*bw_sparrow_file_sink)(unsigned index, const char *bytes, size_t length, void *context);
bool bw_sparrow_files(const bwt_hd_public *account, const char *packet, size_t length,
                      bw_sparrow_file_sink sink, void *context);
#endif
