#ifndef BW_EXPORT_FS_H
#define BW_EXPORT_FS_H
#include <stdbool.h>
#include <stddef.h>

/* Single Secure foreground owner; no concurrent updater/IRQ/core SD access.
 * Open creates a fresh BWTMnnnn directory and returns the planned BITNnnnn
 * final name. Only after all six files are synced and read back is it renamed.
 * A failed export leaves a visibly incomplete BWTMnnnn directory. Never
 * format, delete, truncate or overwrite user files. FAT32, 512-byte sectors.
 * Call close on every exit; false invalidates the current session. */
typedef bool (*bw_card_authorized)(void);
bool bw_export_fs_open(bw_card_authorized gate, char directory[9]);
bool bw_export_fs_file(unsigned index, const char *data, size_t length);
void bw_export_fs_close(void);
#endif
