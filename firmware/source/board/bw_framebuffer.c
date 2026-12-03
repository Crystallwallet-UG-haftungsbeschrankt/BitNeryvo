/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "bw_framebuffer.h"

#include <string.h>

static const uint16_t colors[16] = {
    0x0000,0x0822,0x10a3,0x4a49,0xffff,0xb596,0xfd20,0x4e9f,
    0x3e27,0xf9a4,0xf800,
#if defined(BWT_HD_DEMO) && BWT_HD_DEMO
    /* Unused in the HD application's original boot artwork. Preserve slots
     * 0..10 and 15 exactly, including fault red and legacy gray. */
    0x10c3,0x2986,0x9d35,0xd5af,
#else
    0x07e0,0x07ff,0x001f,0xf81f,
#endif
    0x8410
};

static int color_index(uint16_t color) {
    for (unsigned i=0;i<16u;++i) if (colors[i]==color) return (int)i;
    return -1;
}
bool bw_fb_begin(bw_framebuffer *fb) {
    if (!fb || fb->active) return false;
    fb->portrait_ready=false;
    fb->portrait_active=false;
    fb->portrait_cached=false;
    memcpy(fb->history,fb->working,BW_FB_HISTORY_BYTES);
    fb->error=false;
    fb->active=true;
    return true;
}
bool bw_fb_portrait_begin(bw_framebuffer *fb) {
    if(!fb || fb->active)return false;
    bool cached=fb->presented && fb->portrait_ready;
    if(!cached) {
        if(!bw_fb_begin(fb))return false;
    } else {
        for(unsigned row=0;row<BW_FB_PORTRAIT_CACHED_ROWS;++row)
            memcpy(fb->history+row*BW_FB_PORTRAIT_ROW_BYTES,
                   fb->working+(row+BW_FB_PORTRAIT_Y)*BW_FB_ROW_BYTES+BW_FB_PORTRAIT_X/2u,
                   BW_FB_PORTRAIT_ROW_BYTES);
        fb->error=false;fb->active=true;
    }
    fb->portrait_ready=false;
    fb->portrait_active=true;fb->portrait_cached=cached;
    return true;
}
bool bw_fb_portrait_span(const bw_framebuffer *fb,uint16_t row,unsigned half,
                        uint16_t *x,uint16_t *width) {
    if(!fb || !fb->active || fb->error || !fb->portrait_active || !fb->portrait_cached ||
       row>=BW_FB_PORTRAIT_HEIGHT || half>=2u || !x || !width)return false;
    unsigned first=half*(BW_FB_PORTRAIT_ROW_BYTES/2u);
    unsigned end=first+BW_FB_PORTRAIT_ROW_BYTES/2u;
    if(row<BW_FB_PORTRAIT_CACHED_ROWS) {
        const uint8_t *old=fb->history+(size_t)row*BW_FB_PORTRAIT_ROW_BYTES;
        const uint8_t *now=fb->working+(size_t)(row+BW_FB_PORTRAIT_Y)*BW_FB_ROW_BYTES+BW_FB_PORTRAIT_X/2u;
        while(first<end && old[first]==now[first])++first;
        while(end>first && old[end-1u]==now[end-1u])--end;
    }
    *x=(uint16_t)(BW_FB_PORTRAIT_X+first*2u);
    *width=(uint16_t)((end-first)*2u);
    return true;
}
bool bw_fb_span_rgb565(const bw_framebuffer *fb,uint16_t x,uint16_t y,uint16_t width,
                      uint8_t out[BW_FB_WIDTH*2u]) {
    if(!fb || !fb->active || fb->error || !out || y>=BW_FB_HEIGHT ||
       x>=BW_FB_WIDTH || !width || width>BW_FB_WIDTH-x)return false;
    const uint8_t *row=fb->working+(size_t)y*BW_FB_ROW_BYTES;
    for(unsigned i=0;i<width;++i) {
        unsigned pixel=x+i;
        uint8_t packed=row[pixel/2u];
        uint16_t color=colors[(pixel&1u)?(packed&15u):(packed>>4u)];
        out[2u*i]=(uint8_t)(color>>8u);out[2u*i+1u]=(uint8_t)color;
    }
    return true;
}
bool bw_fb_rect(bw_framebuffer *fb,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color) {
    if (!fb || !fb->active || !w || !h || x>=BW_FB_WIDTH || y>=BW_FB_HEIGHT ||
        w>BW_FB_WIDTH-x || h>BW_FB_HEIGHT-y) return false;
    int index=color_index(color);
    if (index<0) {fb->error=true;return false;}
    if(x==0u && y==0u && w==BW_FB_WIDTH && h==BW_FB_HEIGHT) {
        memset(fb->working,index*0x11,BW_FB_BYTES);
        return true;
    }
    uint8_t *back=fb->working;
    for (uint16_t row=y;row<(uint32_t)y+h;++row) {
        for (uint16_t col=x;col<(uint32_t)x+w;++col) {
            size_t at=(size_t)row*BW_FB_ROW_BYTES+col/2u;
            if (col & 1u) back[at]=(uint8_t)((back[at]&0xf0u)|(unsigned)index);
            else back[at]=(uint8_t)((back[at]&0x0fu)|((unsigned)index<<4));
        }
    }
    return true;
}
bool bw_fb_row_changed(const bw_framebuffer *fb,uint16_t y) {
    if (!fb || !fb->active || fb->error || y>=BW_FB_HEIGHT) return false;
    if (!fb->presented || y>=BW_FB_HISTORY_ROWS) return true;
    size_t at=(size_t)y*BW_FB_ROW_BYTES;
    return memcmp(fb->history+at,fb->working+at,BW_FB_ROW_BYTES)!=0;
}
bool bw_fb_row_rgb565(const bw_framebuffer *fb,uint16_t y,uint8_t out[BW_FB_WIDTH*2u]) {
    if (!fb || !fb->active || fb->error || !out || y>=BW_FB_HEIGHT) return false;
    const uint8_t *row=fb->working+(size_t)y*BW_FB_ROW_BYTES;
    for (unsigned i=0;i<BW_FB_ROW_BYTES;++i) {
        uint16_t a=colors[row[i]>>4u],b=colors[row[i]&0x0fu];
        out[i*4u]=(uint8_t)(a>>8u); out[i*4u+1u]=(uint8_t)a;
        out[i*4u+2u]=(uint8_t)(b>>8u); out[i*4u+3u]=(uint8_t)b;
    }
    return true;
}
void bw_fb_present(bw_framebuffer *fb) {
    if (!fb || !fb->active || fb->error) return;
    fb->presented=true;
    fb->portrait_ready=fb->portrait_active;
    fb->portrait_active=false;fb->portrait_cached=false;
    fb->active=false;
}
void bw_fb_abort(bw_framebuffer *fb) {
    if (!fb) return;
    fb->active=false;
    fb->presented=false;
    fb->error=false;
    fb->portrait_ready=false;fb->portrait_active=false;fb->portrait_cached=false;
}
void bw_fb_scrub_retired(bw_framebuffer *fb) {
    if (!fb || fb->active || !fb->presented) return;
    volatile uint8_t *retired=fb->history;
    for (size_t i=0;i<BW_FB_HISTORY_BYTES;++i) retired[i]=0;
}
uint16_t bw_fb_pixel(const bw_framebuffer *fb,bool back,uint16_t x,uint16_t y) {
    if (!fb || x>=BW_FB_WIDTH || y>=BW_FB_HEIGHT) return 0;
    if(!back && fb->active && fb->portrait_cached) {
        if(x<BW_FB_PORTRAIT_X || x>=BW_FB_PORTRAIT_X+BW_FB_PORTRAIT_WIDTH ||
           y<BW_FB_PORTRAIT_Y || y>=BW_FB_PORTRAIT_Y+BW_FB_PORTRAIT_CACHED_ROWS)return 0;
        size_t at=(size_t)(y-BW_FB_PORTRAIT_Y)*BW_FB_PORTRAIT_ROW_BYTES+
                  (x-BW_FB_PORTRAIT_X)/2u;
        uint8_t packed=fb->history[at];
        return colors[(x&1u)?(packed&15u):(packed>>4u)];
    }
    if (!back && fb->active && y>=BW_FB_HISTORY_ROWS) return 0;
    const uint8_t *p=(!back && fb->active)?fb->history:fb->working;
    uint8_t v=p[(size_t)y*BW_FB_ROW_BYTES+x/2u];
    return colors[(x&1u)?(v&0x0fu):(v>>4u)];
}
