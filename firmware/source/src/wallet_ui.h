#ifndef BW_WALLET_UI_H
#define BW_WALLET_UI_H

#include "wallet_core.h"

/* View and physical-touch controller. The wallet_core owns all policy. */
typedef struct {
    void (*clear)(void *ctx, uint16_t color);
    void (*rect)(void *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                 uint16_t color);
    void (*text)(void *ctx, uint16_t x, uint16_t y, const char *s, uint16_t color);
    void (*small)(void *ctx, uint16_t x, uint16_t y, const char *s, uint16_t color);
    void (*mono)(void *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                 const uint8_t *bits, uint16_t color);
    void *ctx;
} bw_wallet_canvas;

typedef enum {
    BW_UI_BOOT, BW_UI_GATE, BW_UI_PIN, BW_UI_HOME,
    BW_UI_WORDS, BW_UI_CHALLENGE, BW_UI_RECOVERY
} bw_wallet_page;

typedef struct {
    bw_wallet_core *core;
    bw_wallet_page page;
    bw_wallet_state observed_state;
    uint32_t started_ms, last_touch_ms, last_countdown_ms;
    bool touch_down, require_release, dirty;
    uint8_t release_polls;
    char entry[BW_WALLET_PIN_MAX + 1u];
    uint8_t entry_len, word_page;
    bw_wallet_result last_result;
} bw_wallet_ui;

void bw_wallet_ui_init(bw_wallet_ui *ui, bw_wallet_core *core, uint32_t now_ms);
void bw_wallet_ui_tick(bw_wallet_ui *ui, uint32_t now_ms, bool contact,
                       uint16_t x, uint16_t y);
void bw_wallet_ui_draw(bw_wallet_ui *ui, const bw_wallet_canvas *canvas,
                       uint32_t now_ms);

#endif
