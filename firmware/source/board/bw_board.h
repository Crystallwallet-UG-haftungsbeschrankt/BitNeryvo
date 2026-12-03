#ifndef BW_BOARD_H
#define BW_BOARD_H

#include <stdbool.h>
#include <stdint.h>

#define BW_BOARD_WIDTH 320u
#define BW_BOARD_HEIGHT 480u

/* Call once after Pico SDK startup. The board must be powered normally. */
bool bw_board_init(void);
void bw_board_clear(uint16_t rgb565);
/* All drawing is clipped/rejected to the 320x480 portrait panel. */
void bw_board_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
/* 6x8 compact ASCII text, at most 52 characters. Lowercase maps to uppercase. */
void bw_board_text_small(uint16_t x, uint16_t y, const char *text, uint16_t color);
/* Row-major, MSB-first 1-bit bitmap with stride ceil(width/8); transparent zero bits. */
void bw_board_mono_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          const uint8_t *bits, uint16_t color);
/* At most 32 ASCII characters. The wallet target uses a readable OFL bitmap
 * font; the legacy lab retains its original compact status font. */
void bw_board_text(uint16_t x, uint16_t y, const char *text, uint16_t color);
/* Returns true for exactly one valid contact in portrait coordinates. */
bool bw_board_touch(uint16_t *x, uint16_t *y);

/* New RAM-only wallet target only: begin a hidden 4-bpp frame, then present
 * changed rows synchronously. Without BWT_UI_FRAMEBUFFER these return false.
 * abort restores direct polling SPI for the fault display. */
bool bw_board_frame_begin(void);
bool bw_board_frame_end(void);
/* Only for consecutive public identity frames. Outside x=16..303,y=77..368
 * the caller must draw exactly the same pixels as in the first portrait frame.
 * A normal frame or abort invalidates reuse; first portrait is presented normally. */
bool bw_board_portrait_frame_begin(void);
bool bw_board_portrait_frame_end(void);
void bw_board_frame_abort(void);
void bw_board_fault_display_ready(void);

#endif
