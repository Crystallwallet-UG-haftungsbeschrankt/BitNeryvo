/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "../board/bw_framebuffer.h"
#include <stdio.h>
#include <string.h>

static bw_framebuffer frame;
#define CHECK(x) do{if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
static bool zero(const uint8_t *p,size_t n){while(n--)if(*p++)return false;return true;}
int main(void) {
    unsigned round;
    CHECK(bw_fb_begin(&frame));
    CHECK(bw_fb_rect(&frame,0,0,BW_FB_WIDTH,BW_FB_HEIGHT,0xffff));
    bw_fb_present(&frame);bw_fb_scrub_retired(&frame);
    CHECK(bw_fb_pixel(&frame,false,31,31)==0xffff);
    CHECK(zero(frame.history,BW_FB_HISTORY_BYTES));
    for(round=0;round<4;++round) {
        CHECK(bw_fb_begin(&frame));
        CHECK(!memcmp(frame.working,frame.history,BW_FB_HISTORY_BYTES));
        CHECK(!bw_fb_row_changed(&frame,0));
        bw_fb_scrub_retired(&frame); /* Active backbuffer must not be erased. */
        CHECK(!memcmp(frame.working,frame.history,BW_FB_HISTORY_BYTES));
        CHECK(bw_fb_rect(&frame,0,0,BW_FB_WIDTH,BW_FB_HEIGHT,round&1?0xffff:0));
        CHECK(bw_fb_row_changed(&frame,0));
        bw_fb_present(&frame);bw_fb_scrub_retired(&frame);
        CHECK(zero(frame.history,BW_FB_HISTORY_BYTES));
        CHECK(bw_fb_pixel(&frame,false,31,31)==(round&1?0xffff:0));
    }
    puts("PASS: all retired history wiped; complete visible frame and upper-row differential baseline retained");
    return 0;
}
