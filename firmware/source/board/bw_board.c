/* BitNeryvo board adaptation: ST7796 initialisation and pin/touch register
 * definitions adapted from Waveshare RP2350-Touch-LCD-3.5, commit
 * c82c14715b03e32ed1ccc57703ce079ba88e9b59. Local driver integration and
 * framebuffer handling differ from the upstream demo. See vendor/waveshare/
 * NOTICE.md and LICENSE for provenance and retained third-party terms.
 * Attribution added 2026-11-12; no functional change. */
#include "bw_board.h"

#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#include <stddef.h>
#include <string.h>

#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
#include "bw_framebuffer.h"
#include "bw_font_raster.h"
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO
/* Secure-only SAU-default region. Explicitly cleared because this section is
 * NOLOAD and is deliberately outside the SDK's normal BSS range. */
#define BW_FRAME_STORAGE __attribute__((section(".secure_ui_buffers"),aligned(32)))
#else
#define BW_FRAME_STORAGE
#endif
static bw_framebuffer framebuffer BW_FRAME_STORAGE;
static uint8_t frame_line[BW_FB_WIDTH * 2u] BW_FRAME_STORAGE;
#endif

/* Waveshare C/01_GUI, commit c82c14715b03e32ed1ccc57703ce079ba88e9b59.
   The ST7796 initialization values below are adapted from LCD/LCD_3in5.c.
   See ../vendor/waveshare/NOTICE.md for source hashes and license. */
enum {
    LCD_CLK = 18, LCD_MOSI = 19, LCD_DC = 20, LCD_CS = 21,
    LCD_BL = 22, LCD_RST = 23, TOUCH_RST = 24,
    I2C_SDA = 34, I2C_SCL = 35,
    FT_ADDR = 0x38, AXP_ADDR = 0x34,
};

static bool ready;

static void lcd_command(uint8_t cmd) {
    gpio_put(LCD_DC, 0);
    gpio_put(LCD_CS, 0);
    spi_write_blocking(spi0, &cmd, 1);
    gpio_put(LCD_CS, 1);
}

static void lcd_data(const uint8_t *data, size_t len) {
    gpio_put(LCD_DC, 1);
    gpio_put(LCD_CS, 0);
    spi_write_blocking(spi0, data, len);
    gpio_put(LCD_CS, 1);
}

static void lcd_reg(uint8_t cmd, const uint8_t *data, size_t len) {
    lcd_command(cmd);
    if (len) lcd_data(data, len);
}

static bool i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *out, size_t len) {
    return i2c_write_timeout_us(i2c1, addr, &reg, 1, true, 10000) == 1 &&
           i2c_read_timeout_us(i2c1, addr, out, len, false, 10000) == (int)len;
}

static bool lcd_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    if (!ready || !w || !h || x >= BW_BOARD_WIDTH || y >= BW_BOARD_HEIGHT ||
        w > BW_BOARD_WIDTH - x || h > BW_BOARD_HEIGHT - y) return false;
    uint16_t xe = x + w - 1, ye = y + h - 1;
    uint8_t a[4] = {x >> 8, x & 255, xe >> 8, xe & 255};
    uint8_t b[4] = {y >> 8, y & 255, ye >> 8, ye & 255};
    lcd_reg(0x2a, a, sizeof a);
    lcd_reg(0x2b, b, sizeof b);
    lcd_command(0x2c);
    return true;
}

static void lcd_solid(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    if (framebuffer.active) {
        (void)bw_fb_rect(&framebuffer,x,y,w,h,color);
        return;
    }
#endif
    if (!lcd_window(x, y, w, h)) return;
    uint8_t block[64];
    for (size_t i = 0; i < sizeof block; i += 2) {
        block[i] = color >> 8;
        block[i + 1] = color & 255;
    }
    size_t bytes = (size_t)w * h * 2u;
    gpio_put(LCD_DC, 1);
    gpio_put(LCD_CS, 0);
    while (bytes) {
        size_t n = bytes < sizeof block ? bytes : sizeof block;
        spi_write_blocking(spi0, block, n);
        bytes -= n;
    }
    gpio_put(LCD_CS, 1);
}

bool bw_board_init(void) {
    if (ready) return true;
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    memset(&framebuffer,0,sizeof framebuffer);
    memset(frame_line,0,sizeof frame_line);
#endif
    const uint pins[] = {LCD_CS, LCD_DC, LCD_RST, LCD_BL, TOUCH_RST};
    for (size_t i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
        gpio_init(pins[i]);
        gpio_set_dir(pins[i], GPIO_OUT);
    }
    gpio_put(LCD_CS, 1);
    gpio_put(LCD_BL, 0);
    gpio_put(LCD_RST, 1);
    gpio_put(TOUCH_RST, 1);

    spi_init(spi0, 20u * 1000u * 1000u);
    gpio_set_function(LCD_CLK, GPIO_FUNC_SPI);
    gpio_set_function(LCD_MOSI, GPIO_FUNC_SPI);
    i2c_init(i2c1, 400u * 1000u);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    /* Probe both fitted chips before making the display visible. No AXP2101
       charger, rail, or power settings are changed. */
    uint8_t id;
    if (!i2c_read_reg(AXP_ADDR, 0x03, &id, 1) || id != 0x4a) return false;
    gpio_put(TOUCH_RST, 0); sleep_ms(10);
    gpio_put(TOUCH_RST, 1); sleep_ms(300);
    if (!i2c_read_reg(FT_ADDR, 0xa3, &id, 1) || id != 0x64) return false;

    gpio_put(LCD_RST, 0); sleep_ms(100);
    gpio_put(LCD_RST, 1); sleep_ms(100);
    lcd_command(0x11); sleep_ms(120);
    static const uint8_t madctl[] = {0x48}, pixfmt[] = {0x05};
    static const uint8_t f0a[] = {0xc3}, f0b[] = {0x96};
    static const uint8_t b4[] = {0x01}, b7[] = {0xc6};
    static const uint8_t c0[] = {0x80, 0x45}, c1[] = {0x13};
    static const uint8_t c2[] = {0xa7}, c5[] = {0x0a};
    static const uint8_t e8[] = {0x40, 0x8a, 0x00, 0x00, 0x29, 0x19, 0xa5, 0x33};
    static const uint8_t e0[] = {0xd0, 0x08, 0x0f, 0x06, 0x06, 0x33, 0x30,
                                  0x33, 0x47, 0x17, 0x13, 0x13, 0x2b, 0x31};
    static const uint8_t e1[] = {0xd0, 0x0a, 0x11, 0x0b, 0x09, 0x07, 0x2f,
                                  0x33, 0x47, 0x38, 0x15, 0x16, 0x2c, 0x32};
    static const uint8_t f0c[] = {0x3c}, f0d[] = {0x69};
    lcd_reg(0x36, madctl, sizeof madctl);
    lcd_reg(0x3a, pixfmt, sizeof pixfmt);
    lcd_reg(0xf0, f0a, sizeof f0a);
    lcd_reg(0xf0, f0b, sizeof f0b);
    lcd_reg(0xb4, b4, sizeof b4);
    lcd_reg(0xb7, b7, sizeof b7);
    lcd_reg(0xc0, c0, sizeof c0);
    lcd_reg(0xc1, c1, sizeof c1);
    lcd_reg(0xc2, c2, sizeof c2);
    lcd_reg(0xc5, c5, sizeof c5);
    lcd_reg(0xe8, e8, sizeof e8);
    lcd_reg(0xe0, e0, sizeof e0);
    lcd_reg(0xe1, e1, sizeof e1);
    lcd_reg(0xf0, f0c, sizeof f0c);
    lcd_reg(0xf0, f0d, sizeof f0d);
    sleep_ms(120);
    lcd_command(0x21);
    lcd_command(0x29);
    ready = true;
    bw_board_clear(0x0000);
    gpio_put(LCD_BL, 1);
    return true;
}

void bw_board_clear(uint16_t rgb565) {
    lcd_solid(0, 0, BW_BOARD_WIDTH, BW_BOARD_HEIGHT, rgb565);
}

bool bw_board_frame_begin(void) {
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    return ready && bw_fb_begin(&framebuffer);
#else
    return false;
#endif
}

bool bw_board_frame_end(void) {
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    if (!ready || !framebuffer.active || framebuffer.error || framebuffer.portrait_active) {
        bw_fb_abort(&framebuffer);
        return false;
    }
    for (uint16_t y=0;y<BW_FB_HEIGHT;++y) {
        if (!bw_fb_row_changed(&framebuffer,y)) continue;
        if (!bw_fb_row_rgb565(&framebuffer,y,frame_line) ||
            !lcd_window(0,y,BW_FB_WIDTH,1)) {
            bw_fb_abort(&framebuffer);
            return false;
        }
        lcd_data(frame_line,sizeof frame_line);
    }
    bw_fb_present(&framebuffer);
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO
    bw_fb_scrub_retired(&framebuffer);
    volatile uint8_t *retired_line=frame_line;
    for (size_t i=0;i<sizeof frame_line;++i) retired_line[i]=0;
#endif
    return true;
#else
    return false;
#endif
}

bool bw_board_portrait_frame_begin(void) {
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    return ready && bw_fb_portrait_begin(&framebuffer);
#else
    return false;
#endif
}

bool bw_board_portrait_frame_end(void) {
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    if(!ready || !framebuffer.active || framebuffer.error || !framebuffer.portrait_active) {
        bw_fb_abort(&framebuffer);return false;
    }
    if(!framebuffer.portrait_cached) {
        framebuffer.portrait_active=false;
        bool ok=bw_board_frame_end();
        framebuffer.portrait_ready=ok;
        return ok;
    }
    for(uint16_t row=0;row<BW_FB_PORTRAIT_HEIGHT;++row)for(unsigned half=0;half<2u;++half) {
        uint16_t x,width,y=(uint16_t)(BW_FB_PORTRAIT_Y+row);
        if(!bw_fb_portrait_span(&framebuffer,row,half,&x,&width)) {
            bw_fb_abort(&framebuffer);return false;
        }
        if(!width)continue;
        if(!bw_fb_span_rgb565(&framebuffer,x,y,width,frame_line) || !lcd_window(x,y,width,1)) {
            bw_fb_abort(&framebuffer);return false;
        }
        lcd_data(frame_line,(size_t)width*2u);
    }
    bw_fb_present(&framebuffer);
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO
    bw_fb_scrub_retired(&framebuffer);
    volatile uint8_t *retired_line=frame_line;
    for(size_t i=0;i<sizeof frame_line;++i)retired_line[i]=0;
#endif
    return true;
#else
    return false;
#endif
}

void bw_board_frame_abort(void) {
    if (ready) gpio_put(LCD_BL,0);
#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
    bw_fb_abort(&framebuffer);
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO
    /* A stopped UI must not leave mnemonic glyphs in either pixel plane. */
    volatile uint8_t *p=(volatile uint8_t *)&framebuffer;
    for (size_t i=0;i<sizeof framebuffer;++i) p[i]=0;
    p=(volatile uint8_t *)frame_line;
    for (size_t i=0;i<sizeof frame_line;++i) p[i]=0;
#endif
    if (ready) {
        /* Clear sensitive glyphs in RAM before waiting on a faulty bus. */
        while (spi_is_busy(spi0)) tight_loop_contents();
        gpio_put(LCD_CS,1);
    }
#endif
}

void bw_board_fault_display_ready(void) {
    if (ready) gpio_put(LCD_BL,1);
}

void bw_board_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565) {
    lcd_solid(x, y, w, h, rgb565);
}

#if defined(BWT_UI_FRAMEBUFFER) && BWT_UI_FRAMEBUFFER
static void font_span_board(void *ctx,uint16_t x,uint16_t y,uint16_t w,uint16_t color) {
    (void)ctx;
    lcd_solid(x,y,w,1,color);
}
void bw_board_text(uint16_t x,uint16_t y,const char *text,uint16_t color) {
    if (!ready) return;
    bw_font_draw(x,y,text,true,32u,color,font_span_board,NULL);
}
void bw_board_text_small(uint16_t x,uint16_t y,const char *text,uint16_t color) {
    if (!ready) return;
    bw_font_draw(x,y,text,false,52u,color,font_span_board,NULL);
}
#else
/* Compact 5x7 uppercase status alphabet. Lowercase ASCII maps to uppercase.
   Each row is a five-bit bitmap; unknown characters become a blank space. */
static const uint8_t glyphs[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
};
static const uint8_t digits[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},
};
static const uint8_t *glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (c >= 'A' && c <= 'Z') return glyphs[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    static const uint8_t colon[7] = {0,4,4,0,4,4,0};
    static const uint8_t dash[7] = {0,0,0,31,0,0,0};
    static const uint8_t dot[7] = {0,0,0,0,0,12,12};
    static const uint8_t slash[7] = {1,2,2,4,8,8,16};
    static const uint8_t underscore[7] = {0,0,0,0,0,0,31};
    static const uint8_t star[7] = {0,17,10,31,10,17,0};
    return c == ':' ? colon : c == '-' ? dash : c == '.' ? dot :
           c == '/' ? slash : c == '_' ? underscore : c == '*' ? star : NULL;
}

void bw_board_text(uint16_t x, uint16_t y, const char *text, uint16_t color) {
    if (!ready || !text || x >= BW_BOARD_WIDTH || y >= BW_BOARD_HEIGHT) return;
    for (unsigned i = 0; i < 32 && text[i]; ++i) {
        uint32_t cx = (uint32_t)x + i * 12u;
        if (cx + 9u >= BW_BOARD_WIDTH) break;
        const uint8_t *g = glyph(text[i]);
        if (!g) continue;
        for (unsigned row = 0; row < 7; ++row) {
            for (unsigned col = 0; col < 5; ++col) {
                if ((g[row] & (1u << (4u - col))) && y + row * 2u + 1u < BW_BOARD_HEIGHT)
                    lcd_solid(cx + col * 2u, y + row * 2u, 2, 2, color);
            }
        }
    }
}

void bw_board_text_small(uint16_t x, uint16_t y, const char *text, uint16_t color) {
    if (!ready || !text || x >= BW_BOARD_WIDTH || y >= BW_BOARD_HEIGHT) return;
    for (unsigned i = 0; i < 52 && text[i]; ++i) {
        uint32_t cx = (uint32_t)x + i * 6u;
        if (cx + 4u >= BW_BOARD_WIDTH) break;
        const uint8_t *g = glyph(text[i]);
        if (!g) continue;
        for (unsigned row = 0; row < 7; ++row) {
            if (y + row >= BW_BOARD_HEIGHT) break;
            for (unsigned col = 0; col < 5; ++col)
                if (g[row] & (1u << (4u - col)))
                    lcd_solid((uint16_t)(cx + col), (uint16_t)(y + row), 1, 1, color);
        }
    }
}
#endif

void bw_board_mono_bitmap(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          const uint8_t *bits, uint16_t color) {
    if (!ready || !bits || !w || !h || x >= BW_BOARD_WIDTH || y >= BW_BOARD_HEIGHT ||
        w > BW_BOARD_WIDTH - x || h > BW_BOARD_HEIGHT - y) return;
    size_t stride = ((size_t)w + 7u) / 8u;
    for (uint16_t row = 0; row < h; ++row) {
        uint16_t col = 0;
        while (col < w) {
            size_t offset = (size_t)row * stride + col / 8u;
            if (!(bits[offset] & (0x80u >> (col % 8u)))) { ++col; continue; }
            uint16_t start = col;
            do {
                ++col;
                if (col >= w) break;
                offset = (size_t)row * stride + col / 8u;
            } while (bits[offset] & (0x80u >> (col % 8u)));
            lcd_solid((uint16_t)(x + start), (uint16_t)(y + row),
                      (uint16_t)(col - start), 1, color);
        }
    }
}

bool bw_board_touch(uint16_t *x, uint16_t *y) {
    if (!ready || !x || !y) return false;
    uint8_t data[5];
    if (!i2c_read_reg(FT_ADDR, 0x02, data, sizeof data)) return false;
    if ((data[0] & 0x0f) != 1 || (data[0] & 0xf0) != 0) return false;
    /* Event 0 = down, 1 = up, 2 = contact, 3 = reserved.
       Accept down/contact only; an up event must never confirm a hold. */
    uint8_t event = data[1] >> 6;
    if ((event != 0 && event != 2) || (data[3] >> 4) >= 2) return false;
    uint16_t tx = ((uint16_t)(data[1] & 0x0f) << 8) | data[2];
    uint16_t ty = ((uint16_t)(data[3] & 0x0f) << 8) | data[4];
    if (tx >= BW_BOARD_WIDTH || ty >= BW_BOARD_HEIGHT) return false;
    *x = tx;
    *y = ty;
    return true;
}
