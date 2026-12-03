#ifndef BW_SD_MEDIA_BACKEND_H
#define BW_SD_MEDIA_BACKEND_H
#include <stdbool.h>
#include <stdint.h>

/* Exclusive SPI1/GPIO 26,27,28,31 owner. Caller must not use the SD updater,
 * DMA or another core on this bus concurrently. No flash or FatFs access.
 * SDHC/SDXC, 512-byte sectors, SPI CRC enabled. Any failed sector transfer
 * closes the card. A successful write waits for completion and verifies R2. */
/* Board bring-up: hold the card deselected without configuring SPI or touching media. */
void bw_sd_media_init_idle(void);
bool bw_sd_media_open(uint64_t *sector_count);
bool bw_sd_media_read(uint32_t lba, uint8_t dst[512]);
bool bw_sd_media_write(uint32_t lba, const uint8_t src[512]);
void bw_sd_media_close(void);
uint32_t bw_sd_milliseconds(void);
#endif
