#ifndef BW_FONT_RASTER_H
#define BW_FONT_RASTER_H

#include "../assets/fonts/bw_font_noto.h"
#include "../assets/fonts/bw_font_noto_packed.h"
#include <stdbool.h>
#include <stdint.h>

typedef void (*bw_font_span_fn)(void *ctx,uint16_t x,uint16_t y,uint16_t w,uint16_t color);

/* Only ASCII and seven pinned German glyphs are supported. A truncated or
 * malformed sequence consumes one byte, never reads beyond the terminating
 * NUL, and renders '?'. The return value is a Unicode code point. */
static inline unsigned bw_font_next(const char *s,unsigned *bytes) {
    unsigned a=(unsigned char)s[0];
    *bytes=1u;
    if(a<0x80u)return a;
    if(a==0xc3u && s[1]!='\0') {
        unsigned b=(unsigned char)s[1];
        *bytes=2u;
        if(b>=0x80u && b<=0xbfu)return 0xc0u+(b-0x80u);
        *bytes=1u;
    }
    return '?';
}
static inline unsigned bw_font_glyph_count(const char *s) {
    unsigned count=0u,bytes;
    if(!s)return 0u;
    while(*s){(void)bw_font_next(s,&bytes);s+=bytes;count++;}
    return count;
}
static inline int bw_font_extra_index(unsigned cp) {
    switch(cp) {
    case 0xe4u:return 0; case 0xf6u:return 1; case 0xfcu:return 2;
    case 0xc4u:return 3; case 0xd6u:return 4; case 0xdcu:return 5;
    case 0xdfu:return 6; default:return -1;
    }
}

/* The same font spans are used by the board and by the host preview. */
static inline void bw_font_draw(uint16_t x,uint16_t y,const char *text,bool large,
                                unsigned max_chars,uint16_t color,
                                bw_font_span_fn span,void *ctx) {
    if (!text || !span || x>=320u || y>=480u) return;
    unsigned advance=large?BW_FONT_LARGE_ADVANCE:BW_FONT_SMALL_ADVANCE;
    unsigned height=large?BW_FONT_LARGE_HEIGHT:BW_FONT_SMALL_HEIGHT;
    unsigned i=0u;
    while(i<max_chars && *text) {
        unsigned bytes,cp=bw_font_next(text,&bytes);
        text+=bytes;
        unsigned cx=(unsigned)x+i*advance;
        if (cx+advance>320u) break;
        int extra=bw_font_extra_index(cp);
        if(extra<0 && (cp<BW_FONT_FIRST || cp>BW_FONT_LAST))cp='?';
        unsigned index=cp-BW_FONT_FIRST;
        for (unsigned row=0;row<height && (unsigned)y+row<480u;++row) {
            unsigned bits=large?
                bw_font_large_row(extra>=0?95u+(unsigned)extra:index,row):
                (extra>=0?bw_font_small_extra[extra][row]:bw_font_small[index][row]);
            unsigned col=0;
            while (col<advance) {
                if (!(bits & (1u<<(advance-1u-col)))) {++col;continue;}
                unsigned first=col;
                do {++col;} while (col<advance && (bits & (1u<<(advance-1u-col))));
                span(ctx,(uint16_t)(cx+first),(uint16_t)((unsigned)y+row),
                     (uint16_t)(col-first),color);
            }
        }
        ++i;
    }
}

#endif
