/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#ifndef BW_FRAMEBUFFER_H
#define BW_FRAMEBUFFER_H

#include <stdbool.h>
#include <stdint.h>

#define BW_FB_WIDTH 320u
#define BW_FB_HEIGHT 480u
#define BW_FB_ROW_BYTES (BW_FB_WIDTH / 2u)
#define BW_FB_BYTES (BW_FB_ROW_BYTES * BW_FB_HEIGHT)
#define BW_FB_HISTORY_ROWS 256u
#define BW_FB_HISTORY_BYTES (BW_FB_ROW_BYTES * BW_FB_HISTORY_ROWS)
#define BW_FB_PORTRAIT_X 16u
#define BW_FB_PORTRAIT_Y 77u
#define BW_FB_PORTRAIT_WIDTH 288u
#define BW_FB_PORTRAIT_HEIGHT 292u
#define BW_FB_PORTRAIT_ROW_BYTES (BW_FB_PORTRAIT_WIDTH / 2u)
#define BW_FB_PORTRAIT_CACHED_ROWS (BW_FB_HISTORY_BYTES / BW_FB_PORTRAIT_ROW_BYTES)

/* A complete 4-bpp working frame and an exact history of the upper 256 rows.
 * The remaining rows are always sent to the display, even if unchanged.
 * No resolution/color loss, dynamic allocation, DMA, hashes or NS memory. */
typedef struct {
    uint8_t working[BW_FB_BYTES];
    uint8_t history[BW_FB_HISTORY_BYTES];
    bool presented, active, error;
    bool portrait_ready, portrait_active, portrait_cached;
} bw_framebuffer;

bool bw_fb_begin(bw_framebuffer *fb);
/* Public portrait only. Everything outside its region must stay unchanged.
 * First frame uses the normal presentation; only consecutive successful
 * portrait frames reuse history as 284 tightly packed portrait rows. */
bool bw_fb_portrait_begin(bw_framebuffer *fb);
bool bw_fb_portrait_span(const bw_framebuffer *fb,uint16_t row,unsigned half,
                        uint16_t *x,uint16_t *width);
bool bw_fb_span_rgb565(const bw_framebuffer *fb,uint16_t x,uint16_t y,uint16_t width,
                      uint8_t out[BW_FB_WIDTH*2u]);
bool bw_fb_rect(bw_framebuffer *fb,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t rgb565);
bool bw_fb_row_changed(const bw_framebuffer *fb,uint16_t y);
bool bw_fb_row_rgb565(const bw_framebuffer *fb,uint16_t y,uint8_t out[BW_FB_WIDTH*2u]);
void bw_fb_present(bw_framebuffer *fb);
/* Clear every retired history byte after a successful present. The full
 * working frame retains exactly the visible frame for subsequent partial draws. */
void bw_fb_scrub_retired(bw_framebuffer *fb);
void bw_fb_abort(bw_framebuffer *fb);
/* Inspection helper: back=true reads the complete working frame. While a frame
 * is active, back=false reads old cached rows only; uncached old rows return 0.
 * During a cached portrait frame, old pixels are available only inside the
 * 288x284 cached portrait region; all other old pixels return 0.
 * After present, back=false reads the complete displayed working frame. */
uint16_t bw_fb_pixel(const bw_framebuffer *fb,bool back,uint16_t x,uint16_t y);

#endif
