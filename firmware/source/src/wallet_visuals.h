#ifndef BW_WALLET_VISUALS_H
#define BW_WALLET_VISUALS_H

#include "wallet_ui.h"
#include "../board/bw_font_raster.h"
#include "../assets/bw_premium_assets.h"
#include "../assets/bw_packed_glyph_metrics.h"
#include <stddef.h>

typedef struct {
    const uint8_t *data,*symbols,*counts;
    size_t bytes,symbol_count;
} bw_visual_huffman;
#include "../assets/bw_packed_visuals.h"

/* Canonical codes have at most 15 bits. Every bit, symbol and output byte is
 * bounded; a truncated or invalid asset stops rendering without a heap or a
 * large decompression buffer. The caller supplies an exact per-item bit end. */
static inline bool bw_visual_huffman_byte(const bw_visual_huffman *h,size_t *at,size_t end,uint8_t *out) {
    unsigned code=0,first=0,index=0;
    if(!h || !at || !out || end>h->bytes*8u || *at>end)return false;
    for(unsigned length=1;length<=15u;++length) {
        if(*at==end)return false;
        code=(code<<1u)|((h->data[*at/8u]>>(7u-(unsigned)(*at&7u)))&1u);
        ++*at;
        unsigned count=h->counts[length];
        if(code>=first && code-first<count) {
            index+=code-first;
            if(index>=h->symbol_count)return false;
            *out=h->symbols[index];return true;
        }
        index+=count;first=(first+count)<<1u;
    }
    return false;
}
static inline bool bw_visual_huffman_span(const bw_visual_huffman *h,size_t at,size_t end,
                                          uint8_t *out,size_t capacity,size_t *written) {
    size_t count=0;
    if(!out || !written || !h || at>end || end>h->bytes*8u)return false;
    while(at<end) {
        if(count==capacity || !bw_visual_huffman_byte(h,&at,end,&out[count]))return false;
        ++count;
    }
    *written=count;return true;
}

_Static_assert(sizeof bw_visual_portrait_packed<65536u,"Portrait stream size");
_Static_assert(sizeof bw_visual_portrait_dictionary==15u,"Portrait dictionary");
_Static_assert(sizeof bw_visual_portrait_offsets/sizeof bw_visual_portrait_offsets[0]==293u,"Portrait rows");
_Static_assert(sizeof bw_visual_emblem_bits==(26u*29u+7u)/8u,"Emblem size");

/* Presentation only. No heap, frame buffers, randomness or wallet state.
 * Every emitted rectangle is wholly inside the physical 320x480 display. */
static inline bool bw_visual_bounds(int x,int y,int w,int h) {
    return x>=0 && x<320 && y>=0 && y<480 && w>0 && h>0 &&
           w<=320-x && h<=480-y;
}
static inline void bw_visual_rect(const bw_wallet_canvas *c,int x,int y,int w,int h,uint16_t color) {
    if(c && c->rect && bw_visual_bounds(x,y,w,h))
        c->rect(c->ctx,(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h,color);
}
static inline int bw_visual_inset(int row,int h,int r) {
    int dy=row<r?r-1-row:(row>=h-r?row-(h-r):0);
    int inset=0;
    while(inset<r && (r-1-inset)*(r-1-inset)+dy*dy>r*r)++inset;
    return inset;
}
static inline void bw_visual_round_rect(const bw_wallet_canvas *c,int x,int y,int w,int h,int r,uint16_t color) {
    if(!bw_visual_bounds(x,y,w,h) || r<0 || r>16 || r>w/2 || r>h/2)return;
    for(int row=0;row<h;++row) {
        int inset=bw_visual_inset(row,h,r);
        bw_visual_rect(c,x+inset,y+row,w-2*inset,1,color);
    }
}
static inline void bw_visual_stroke_rect(const bw_wallet_canvas *c,int x,int y,int w,int h,int r,uint16_t color) {
    if(!bw_visual_bounds(x,y,w,h) || r<0 || r>16 || r>w/2 || r>h/2)return;
    for(int row=0;row<h;++row) {
        int inset=bw_visual_inset(row,h,r);
        if(row==0 || row==h-1)bw_visual_rect(c,x+inset,y+row,w-2*inset,1,color);
        else {
            int adjacent=bw_visual_inset(row<r?row-1:row+1,h,r);
            int edge=adjacent>inset?adjacent-inset:1;
            bw_visual_rect(c,x+inset,y+row,edge,1,color);
            bw_visual_rect(c,x+w-inset-edge,y+row,edge,1,color);
        }
    }
}

typedef struct { const uint8_t *metrics; const uint8_t *bits; size_t bytes; } bw_visual_font;
static inline bw_visual_font bw_visual_select_font(unsigned size) {
    bw_visual_font f;
    switch(size) {
    case 12:f.metrics=bw_font_metrics_12;f.bits=bw_visual_font_12_bits;f.bytes=sizeof bw_visual_font_12_bits;break;
    case 18:f.metrics=bw_font_metrics_18;f.bits=bw_visual_font_18_bits;f.bytes=sizeof bw_visual_font_18_bits;break;
    case 24:f.metrics=bw_font_metrics_24;f.bits=NULL;f.bytes=sizeof bw_visual_font_24_bits;break;
    default:f.metrics=bw_font_metrics_15;f.bits=bw_visual_font_15_bits;f.bytes=sizeof bw_visual_font_15_bits;break;
    }
    return f;
}
static inline uint32_t bw_visual_metric(const bw_visual_font *f,unsigned glyph) {
    if(!f || !f->metrics || glyph>=102u)return 0;
    const uint8_t *p=f->metrics+glyph*3u;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);
}
/* Fixed 102-glyph table; offset is the bounded prefix of original bitmap
 * lengths. No heap, changed pixel, unbounded walk or larger raster buffer. */
static inline bw_visual_glyph bw_visual_metrics(const bw_visual_font *f,unsigned glyph) {
    bw_visual_glyph result={0};
    if(glyph>=102u)return result;
    uint32_t value=bw_visual_metric(f,glyph);
    result.width=(uint8_t)(value&31u);result.advance=(uint8_t)((value>>5)&31u);
    result.top=(uint8_t)((value>>10)&31u);result.height=(uint8_t)((value>>15)&31u);
    result.left=(int8_t)-(int)((value>>20)&3u);
    for(unsigned i=0;i<glyph;++i) {
        value=bw_visual_metric(f,i);
        result.offset=(uint16_t)(result.offset+(((value&31u)*((value>>15)&31u)+7u)/8u));
    }
    return result;
}
static inline unsigned bw_visual_glyph_index(unsigned cp) {
    int extra=bw_font_extra_index(cp);
    if(extra>=0)return 95u+(unsigned)extra;
    return cp>=32u && cp<=126u?cp-32u:'?'-32u;
}
static inline int bw_visual_width(const char *s,unsigned size) {
    bw_visual_font f=bw_visual_select_font(size);
    int width=0;
    if(!s)return 0;
    for(unsigned i=0;i<128u && *s;++i) {
        unsigned bytes,cp=bw_font_next(s,&bytes);
        s+=bytes;
        width+=(int)((bw_visual_metric(&f,bw_visual_glyph_index(cp))>>5)&31u);
    }
    return width;
}
static inline void bw_visual_text(const bw_wallet_canvas *c,int x,int y,const char *s,unsigned size,uint16_t color) {
    bw_visual_font f=bw_visual_select_font(size);
    if(!c || !s || x<0 || y<0 || x>=320 || y>=480)return;
    for(unsigned i=0;i<128u && *s && x<320;++i) {
        unsigned bytes,cp=bw_font_next(s,&bytes);
        bw_visual_glyph decoded=bw_visual_metrics(&f,bw_visual_glyph_index(cp));
        const bw_visual_glyph *g=&decoded;
        s+=bytes;
        size_t count=(size_t)g->width*g->height;
        if(g->width>40u || g->height>40u || g->top>40u ||
           g->offset>f.bytes || (count+7u)/8u>f.bytes-g->offset)return;
        uint8_t glyph_bits[64];
        const uint8_t *bits=f.bits;
        size_t offset=g->offset;
        if(!bits) {
            unsigned glyph=bw_visual_glyph_index(cp);
            size_t written=0;
            if(!bw_visual_huffman_span(&bw_packed_font24,bw_packed_font24_offsets[glyph],
                bw_packed_font24_offsets[glyph+1u],glyph_bits,sizeof glyph_bits,&written) ||
                written!=(count+7u)/8u)return;
            bits=glyph_bits;offset=0;
        }
        for(unsigned row=0;row<g->height;++row) {
            unsigned col=0;
            while(col<g->width) {
                size_t bit=(size_t)row*g->width+col;
                if(!(bits[offset+bit/8u]&(0x80u>>(bit&7u)))){++col;continue;}
                unsigned first=col++;
                while(col<g->width) {
                    bit=(size_t)row*g->width+col;
                    if(!(bits[offset+bit/8u]&(0x80u>>(bit&7u))))break;
                    ++col;
                }
                bw_visual_rect(c,x+g->left+(int)first,y+g->top+(int)row,(int)(col-first),1,color);
            }
        }
        x+=g->advance;
    }
}

/* Fixed assets are trusted compiled constants; lengths are nevertheless checked
 * before reads, and row boundaries before any canvas call. */
static inline void bw_visual_boot_logo(const bw_wallet_canvas *c) {
    size_t at=0;
    const size_t end=bw_packed_boot_offsets[1];
    for(unsigned row=0;row<288u;) {
        uint8_t repeat;
        if(!bw_visual_huffman_byte(&bw_packed_boot,&at,end,&repeat) || !repeat || repeat>288u-row)return;
        unsigned col=0;
        while(col<288u) {
            uint8_t code;
            if(!bw_visual_huffman_byte(&bw_packed_boot,&at,end,&code))return;
            unsigned n=code&15u;
            if(!n) {
                uint8_t length;
                if(!bw_visual_huffman_byte(&bw_packed_boot,&at,end,&length))return;
                n=length;
                if(n<16u)return;
            }
            if(n>288u-col)return;
            bw_visual_rect(c,16+(int)col,78+(int)row,(int)n,repeat,bw_visual_boot_palette[code>>4u]);
            col+=n;
        }
        row+=repeat;
    }
}
static inline unsigned bw_visual_pixel2(const uint8_t *pixels,size_t i) {
    return (pixels[i/4u]>>(6u-2u*(unsigned)(i&3u)))&3u;
}
static inline void bw_visual_image2(const bw_wallet_canvas *c,int x,int y,unsigned w,unsigned h,
                                  const uint8_t *pixels,size_t bytes,const uint16_t palette[4]) {
    if(w>320u || h>480u || !bw_visual_bounds(x,y,(int)w,(int)h) ||
       !pixels || !palette || ((size_t)w*h+3u)/4u>bytes)return;
    for(unsigned row=0;row<h;++row) {
        unsigned col=0;
        while(col<w) {
            unsigned first=col,color=bw_visual_pixel2(pixels,(size_t)row*w+col++);
            while(col<w && bw_visual_pixel2(pixels,(size_t)row*w+col)==color)++col;
            bw_visual_rect(c,x+(int)first,y+(int)row,(int)(col-first),1,palette[color]);
        }
    }
}
static inline void bw_visual_sparrow(const bw_wallet_canvas *c,int x,int y,unsigned size) {
    if(size==28u)bw_visual_image2(c,x,y,28u,28u,bw_visual_sparrow_28,sizeof bw_visual_sparrow_28,bw_visual_sparrow_palette);
    else if(size==80u)bw_visual_image2(c,x,y,80u,80u,bw_visual_sparrow_80,sizeof bw_visual_sparrow_80,bw_visual_sparrow_palette);
}
static inline void bw_visual_emblem(const bw_wallet_canvas *c,int x,int y) {
    if(!bw_visual_bounds(x,y,26,29))return;
    for(unsigned row=0;row<29u;++row)for(unsigned col=0;col<26u;++col) {
        unsigned bit=row*26u+col;
        if(bw_visual_emblem_bits[bit/8u]&(0x80u>>(bit&7u)))
            bw_visual_rect(c,x+(int)col,y+(int)row,1,1,0xffffu);
    }
}
/* Each byte stores a 1..64 pixel run: high two bits color, low six bits
 * length minus one. Offsets make every row independent and bound all reads. */
static inline bool bw_visual_portrait_row(const bw_wallet_canvas *c,int x,int y,unsigned row,
                                         const uint16_t palette[4],const uint8_t *runs,size_t bytes,
                                         const uint16_t offsets[293]) {
    if(!runs || !offsets || !palette || row>=292u)return false;
    size_t at=offsets[row],end=offsets[row+1u];
    if(at>end || end>bytes)return false;
    unsigned col=0;
    while(at<end) {
        uint8_t token=runs[at++];
        unsigned length=(token&63u)+1u;
        if(length>288u-col)return false;
        bw_visual_rect(c,x+(int)col,y+(int)row,(int)length,1,palette[token>>6u]);
        col+=length;
    }
    return col==288u;
}
static inline unsigned bw_visual_nibble(const uint8_t *data,size_t at) {
    return (data[at/2u]>>((at&1u)?0u:4u))&15u;
}
/* Lossless dictionary of the original run tokens. The sole escape consumes
 * two additional nibbles. Each row has independent byte bounds, at most 288
 * emitted runs and at most one zero padding nibble. No framebuffer or heap. */
static inline bool bw_visual_portrait_packed_span(const bw_wallet_canvas *c,int x,int y,unsigned row,
    const uint16_t palette[4],const uint8_t *data,size_t bytes,
    size_t at,size_t end,const uint8_t dictionary[15]) {
    if(!data || !dictionary || !palette || row>=292u)return false;
    if(at>end || end>bytes)return false;
    at*=2u;end*=2u;
    unsigned col=0;
    while(col<288u) {
        if(at>=end)return false;
        unsigned code=bw_visual_nibble(data,at++),token;
        if(code==15u) {
            if(end-at<2u)return false;
            token=bw_visual_nibble(data,at)<<4u;
            token|=bw_visual_nibble(data,at+1u);at+=2u;
        } else token=dictionary[code];
        unsigned length=(token&63u)+1u;
        if(length>288u-col)return false;
        bw_visual_rect(c,x+(int)col,y+(int)row,(int)length,1,palette[token>>6u]);
        col+=length;
    }
    return at==end || (at+1u==end && bw_visual_nibble(data,at)==0u);
}
static inline bool bw_visual_portrait_packed_row(const bw_wallet_canvas *c,int x,int y,unsigned row,
    const uint16_t palette[4],const uint8_t *data,size_t bytes,
    const uint16_t offsets[293],const uint8_t dictionary[15]) {
    if(!offsets || row>=292u)return false;
    return bw_visual_portrait_packed_span(c,x,y,row,palette,data,bytes,
        offsets[row],offsets[row+1u],dictionary);
}
/* A center-opening light aperture reveals the original two-bit portrait. The
 * moving rim adds a fine gold line and recolors lit artwork. The face returns
 * byte-for-byte to its original palette for the final 600 ms. */
static inline uint16_t bw_visual_portrait_light(unsigned source,unsigned col,unsigned left,
                                               unsigned right,bool settled) {
    static const uint16_t original[4]={0x0000u,0x8410u,0xffffu,0xf800u};
    static const uint16_t shadow[4]={0x0000u,0x10c3u,0x4a49u,0x0000u};
    static const uint16_t halo[4]={0x0000u,0x9d35u,0xd5afu,0xfd20u};
    if(settled)return original[source];
    if(col<left || col>=right)return shadow[source];
    if(col-left<9u || right-1u-col<9u)return halo[source];
    return original[source];
}
static inline unsigned bw_visual_portrait_segment_end(unsigned col,unsigned stop,
                                                      unsigned left,unsigned right) {
    unsigned edge=stop;
    if(col<left)edge=left;
    else if(col<right) {
        if(col-left<9u)edge=left+9u<right?left+9u:right;
        else if(col<right-9u)edge=right-9u;
        else edge=right;
    }
    return edge<stop?edge:stop;
}
static inline void bw_visual_portrait(const bw_wallet_canvas *c,int x,int y,uint32_t elapsed_ms) {
    if(!bw_visual_bounds(x,y,288,292))return;
    /* A gentle acceleration and deceleration preserve visible progress at a
     * 33 ms cadence. Only the integer aperture moves; colors never oscillate. */
    bool settled=elapsed_ms>=2400u;
    unsigned half=144u;
    if(!settled) {
        int32_t p=(int32_t)(elapsed_ms*256u/2400u);
        int32_t ease=p+(3*p*(256-p)*(2*p-256))/(5*256*256);
        half=(unsigned)((144*ease+128)/256);
    }
    unsigned left=144u-half,right=144u+half;
    for(unsigned row=0;row<292u;++row) {
        uint8_t packed_row[60];
        size_t written=0;
        if(!bw_visual_huffman_span(&bw_packed_portrait,bw_packed_portrait_offsets[row],
            bw_packed_portrait_offsets[row+1u],packed_row,sizeof packed_row,&written))return;
        size_t at=0,end=written*2u;
        unsigned col=0;
        while(col<288u) {
            if(at>=end)return;
            unsigned code=bw_visual_nibble(packed_row,at++),token;
            if(code==15u) {
                if(end-at<2u)return;
                token=bw_visual_nibble(packed_row,at)<<4u;
                token|=bw_visual_nibble(packed_row,at+1u);at+=2u;
            } else token=bw_visual_portrait_dictionary[code];
            unsigned length=(token&63u)+1u,source=token>>6u;
            if(length>288u-col)return;
            unsigned stop=col+length;
            while(col<stop) {
                unsigned first=col;
                uint16_t color=bw_visual_portrait_light(source,col,left,right,settled);
                col=settled?stop:bw_visual_portrait_segment_end(col,stop,left,right);
                /* The identity page clears the entire canvas to black first.
                 * Omit dark runs instead of issuing thousands of no-op rects. */
                if(color)bw_visual_rect(c,x+(int)first,y+(int)row,(int)(col-first),1,color);
            }
        }
        if(at!=end && !(at+1u==end && bw_visual_nibble(packed_row,at)==0u))return;
        if(!settled && row>=45u && row<260u) {
            bw_visual_rect(c,x+(int)left,y+(int)row,1,1,0x9d35u);
            if(right<288u)bw_visual_rect(c,x+(int)right,y+(int)row,1,1,0x9d35u);
        }
    }
}

#endif
