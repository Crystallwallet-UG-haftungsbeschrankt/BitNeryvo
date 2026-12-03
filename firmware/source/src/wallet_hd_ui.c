#include "wallet_hd_ui.h"
#include "bwt_ui_text.h"
#include "../board/bw_font_raster.h"
#include "wallet_visuals.h"
/* Donation UI additions: Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "donation_address.h"
#include "wallet_address_qr.h"
#include "../vendor/nayuki-qrcodegen/qrcodegen.h"
#include <stdio.h>
#include <string.h>

static int ui_english;
int bwt_ui_is_english(void) { return ui_english; }
const char *bwt_ui_text(const char *de,const char *en) {
    return ui_english && en ? en : de;
}

#define C_BG 0x0000u
#define C_PANEL 0x10c3u
#define C_EDGE 0x2986u
#define C_WHITE 0xffffu
#define C_DIM 0x9d35u
#define C_GOLD 0xd5afu
#define C_RED 0xf9a4u
#define C_GREEN 0x3e27u
#define C_BLUE 0x4e9fu
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#define BW_HDUI_EXPORT_LAST_PAGE 4u
#else
#define BW_HDUI_EXPORT_LAST_PAGE 3u
#endif

static void put(const bw_wallet_canvas *c,int x,int y,const char *s,uint16_t color) {
    if (c->text) c->text(c->ctx,(uint16_t)x,(uint16_t)y,s,color);
}
static void small(const bw_wallet_canvas *c,int x,int y,const char *s,uint16_t color) {
    if (c->small) c->small(c->ctx,(uint16_t)x,(uint16_t)y,s,color);
}
static void box(const bw_wallet_canvas *c,int x,int y,int w,int h,uint16_t color) {
    if(c->rect)c->rect(c->ctx,(uint16_t)x,(uint16_t)y,(uint16_t)w,(uint16_t)h,color);
}
static void button(const bw_wallet_canvas *c,int x,int y,int w,int h,
                   const char *label,uint16_t color) {
    uint16_t fill=color==C_BLUE?C_GOLD:color;
    int tx=x+(w-bw_visual_width(label,15))/2;
    if(fill!=C_EDGE)bw_visual_round_rect(c,x,y,w,h,7,fill);
    bw_visual_stroke_rect(c,x,y,w,h,7,fill==C_PANEL?C_EDGE:fill);
    if(tx<x+3)tx=x+3;
    bw_visual_text(c,tx,y+(h-15)/2,label,15,
        fill==C_GOLD?C_BG:fill==C_EDGE?C_DIM:C_WHITE);
}
static void heading(const bw_wallet_canvas *c,int y,const char *s,uint16_t color) {
    bw_visual_text(c,17,y,s,bw_visual_width(s,24)<=286?24:18,color);
}
static void content_panel(const bw_wallet_canvas *c,int y,int h) {
    bw_visual_round_rect(c,8,y,304,h,7,C_PANEL);
    bw_visual_stroke_rect(c,8,y,304,h,7,C_EDGE);
}
static void boot_logo(const bw_wallet_canvas *c) {
    bw_visual_boot_logo(c);
}
enum home_action {
    HOME_NEW, HOME_RECOVERY, HOME_ADDRESSES, HOME_EXPORT, HOME_SIGN, HOME_MORE,
    HOME_LOCK, HOME_ACTION_COUNT
};
typedef struct {
    uint16_t x, y, w, h, background, ink;
    const char *label, *second_line;
} home_tile;

enum more_action {
    MORE_NAME, MORE_RECOGNITION, MORE_DELETE, MORE_FIRMWARE,
    MORE_DIAGNOSTICS, MORE_PHRASE, MORE_DONATION, MORE_ACTION_COUNT
};

static const home_tile more_tiles[MORE_ACTION_COUNT] = {
    [MORE_NAME]        = {14,116,92,96,0x4a49,C_GOLD,"Walletname",NULL},
    [MORE_RECOGNITION] = {114,116,92,96,0x2986,C_WHITE,"Antiphishing",NULL},
    [MORE_DELETE]      = {214,116,92,96,0xf800,C_WHITE,"Wallet", "löschen"},
    [MORE_FIRMWARE]    = {14,220,92,96,0x10c3,C_BLUE,"Firmware", "Prüfung"},
    [MORE_DIAGNOSTICS] = {114,220,92,96,0x3e27,C_BG,"Entropie", "& Krypto"},
    [MORE_PHRASE]      = {214,220,92,96,0x9d35,C_BG,"Passphrase",NULL},
    [MORE_DONATION]    = {16,330,288,52,C_PANEL,C_GOLD,"SPENDE",NULL}
};

static const home_tile source_tiles[3] = {
    {14,145,92,116,0x4a49,C_GOLD,"Hardware", "RNG"},
    {114,145,92,116,0x2986,C_WHITE,"100+", "Würfel"},
    {214,145,92,116,0x3e27,C_BG,"Würfel", "+ RNG"}
};

static unsigned tile_at(const home_tile *tiles,unsigned count,unsigned x,unsigned y) {
    for(unsigned i=0;i<count;++i) {
        const home_tile *t=&tiles[i];
        if(x>=t->x && x<(unsigned)t->x+t->w && y>=t->y && y<(unsigned)t->y+t->h)
            return i;
    }
    return count;
}

/* Only static launcher labels enter this mapping, never wallet data. */
static const char *tile_text(const char *de) {
    if(!de)return NULL;
    if(strcmp(de,"Neue Wallet")==0)return bwt_ui_text(de,"New wallet");
    if(strcmp(de,"24 Wörter")==0)return bwt_ui_text(de,"24 words");
    if(strcmp(de,"Adressen")==0)return bwt_ui_text(de,"Addresses");
    if(strcmp(de,"Signieren")==0)return bwt_ui_text(de,"Sign");
    if(strcmp(de,"Mehr")==0)return bwt_ui_text(de,"More");
    if(strcmp(de,"Sperren")==0)return bwt_ui_text(de,"Lock");
    if(strcmp(de,"Walletname")==0)return bwt_ui_text(de,"Wallet name");
    if(strcmp(de,"Wallet")==0)return bwt_ui_text(de,"Delete");
    if(strcmp(de,"löschen")==0)return bwt_ui_text(de,"wallet");
    if(strcmp(de,"Entropie")==0)return bwt_ui_text(de,"Entropy");
    if(strcmp(de,"Prüfung")==0)return bwt_ui_text(de,"Check");
    if(strcmp(de,"& Krypto")==0)return bwt_ui_text(de,"& Crypto");
    if(strcmp(de,"Würfel")==0)return bwt_ui_text(de,"Dice");
    if(strcmp(de,"SPENDE")==0)return bwt_ui_text(de,"DONATE");
    return de;
}

static void launcher_tile(const bw_wallet_canvas *c,const home_tile *t,
                          void (*icon)(const bw_wallet_canvas *,unsigned,int,int),unsigned action) {
    int center=t->x+t->w/2,compact=t->h<110;
    int label_y=t->y+(compact?55:76);
    /* A quiet, single-material surface survives the native 16-colour panel.
       The visible card exactly matches the existing touch rectangle. */
    bw_visual_round_rect(c,t->x,t->y,t->w,t->h,14,C_PANEL);
    bw_visual_stroke_rect(c,t->x,t->y,t->w,t->h,14,C_EDGE);
    box(c,center-10,t->y,20,1,C_GOLD);
    icon(c,action,center-18,t->y+(compact?11:21));
    if(!compact)box(c,center-14,t->y+64,28,1,C_EDGE);
    const char *label=tile_text(t->label);
    bw_visual_text(c,center-bw_visual_width(label,15)/2,label_y,label,15,C_WHITE);
    if(t->second_line)
        bw_visual_text(c,center-bw_visual_width(tile_text(t->second_line),15)/2,
                       label_y+18,tile_text(t->second_line),15,C_DIM);
}

/* Drawing and touch recognition use the same launcher geometry. */
static const home_tile home_tiles[HOME_ACTION_COUNT] = {
    [HOME_NEW]       = {14, 124, 92, 116, 0x4a49, 0xd5af, "Neue Wallet", NULL},
    [HOME_RECOVERY]  = {114,124, 92, 116, 0x2986, 0xffff, "24 Wörter", "Recovery"},
    [HOME_ADDRESSES] = {214,124, 92, 116, 0x0822, 0x4e9f, "Adressen", NULL},
    [HOME_EXPORT]    = {14, 252, 92, 116, 0x10c3, 0xb596, "Sparrow", "Export"},
    [HOME_SIGN]      = {114,252, 92, 116, 0x3e27, 0x0000, "Signieren", NULL},
    [HOME_MORE]      = {214,252, 92, 116, 0x9d35, 0x0000, "Mehr", NULL},
    [HOME_LOCK]      = {16, 394,288,  50, C_PANEL, C_DIM, "Sperren", NULL}
};

static enum home_action home_action_at(unsigned x,unsigned y) {
    return (enum home_action)tile_at(home_tiles,HOME_ACTION_COUNT,x,y);
}

static void launcher_sparrow(const bw_wallet_canvas *c,int x,int y) {
    /* Reuse the original export-page artwork, area-sampled 80 -> 40 px.
       Its quiet warm greys remain intact; partial coverage uses only existing
       board colours. No new asset, palette entry or framebuffer is required. */
    static const uint16_t tones[13]={
        C_PANEL,C_EDGE,C_EDGE,0x4a49u,0x4a49u,0x4a49u,
        0x8410u,0x8410u,0x8410u,0x8410u,0xb596u,0xb596u,0xb596u
    };
    for(unsigned row=0;row<40u;++row)for(unsigned col=0;col<40u;++col) {
        size_t at=(size_t)(row*2u)*80u+col*2u;
        unsigned coverage=bw_visual_pixel2(bw_visual_sparrow_80,at)+
            bw_visual_pixel2(bw_visual_sparrow_80,at+1u)+
            bw_visual_pixel2(bw_visual_sparrow_80,at+80u)+
            bw_visual_pixel2(bw_visual_sparrow_80,at+81u);
        bw_visual_rect(c,x+(int)col,y+(int)row,1,1,tones[coverage]);
    }
}

/* Fixed-palette pastel accents: a quarter colour and three quarters neutral
   make the existing saturated entries quiet at native pixel density. The
   regular 2x2 pattern never changes between frames and needs no new colours. */
typedef struct {
    const bw_wallet_canvas *canvas;
    uint16_t neutral,accent;
} launcher_tint;

static void launcher_tint_rect(void *ctx,uint16_t x,uint16_t y,uint16_t w,
                               uint16_t h,uint16_t color) {
    const launcher_tint *t=(const launcher_tint *)ctx;
    if(color!=C_GOLD || t->neutral==t->accent) {
        bw_visual_rect(t->canvas,x,y,w,h,color==C_GOLD?t->neutral:color);
        return;
    }
    for(unsigned row=0;row<h;++row)for(unsigned col=0;col<w;++col) {
        int px=(int)x+(int)col,py=(int)y+(int)row;
        bw_visual_rect(t->canvas,px,py,1,1,
            (!(px&1) && !(py&1))?t->accent:t->neutral);
    }
}

static void launcher_tinted_icon(const bw_wallet_canvas *c,unsigned action,int x,int y,
    void (*shape)(const bw_wallet_canvas *,unsigned,int,int),uint16_t neutral,uint16_t accent) {
    launcher_tint tint={c,neutral,accent};
    bw_wallet_canvas tinted=*c;
    tinted.rect=launcher_tint_rect;tinted.ctx=&tint;
    shape(&tinted,action,x,y);
}

static void home_icon_shape(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t ink=C_GOLD;
    switch(action) {
    case HOME_NEW:
        bw_visual_round_rect(c,x+1,y+5,34,24,5,ink);
        bw_visual_round_rect(c,x+3,y+8,30,19,3,C_PANEL);
        box(c,x+15,y+11,3,13,ink);box(c,x+10,y+16,13,3,ink);
        break;
    case HOME_RECOVERY:
        bw_visual_round_rect(c,x+8,y+3,22,28,4,ink);
        bw_visual_round_rect(c,x+10,y+5,18,24,2,C_PANEL);
        box(c,x+14,y+9,10,2,ink);box(c,x+14,y+14,8,2,ink);
        box(c,x+3,y+19,16,3,ink);
        for(int i=0;i<6;++i){box(c,x+2+i,y+19-i,3,2,ink);box(c,x+2+i,y+21+i,3,2,ink);}
        break;
    case HOME_ADDRESSES:
        bw_visual_round_rect(c,x+1,y+5,34,24,5,ink);
        bw_visual_round_rect(c,x+3,y+7,30,20,3,C_PANEL);
        bw_visual_round_rect(c,x+7,y+10,6,6,3,ink);
        bw_visual_round_rect(c,x+5,y+18,10,5,2,ink);
        box(c,x+19,y+13,10,2,ink);box(c,x+19,y+19,7,2,ink);
        break;
    case HOME_EXPORT: {
        launcher_sparrow(c,x-2,y-2);
        break;
    }
    case HOME_SIGN:
        for(int i=0;i<17;++i) {
            box(c,x+7+i,y+24-i,2,2,ink);
            box(c,x+11+i,y+28-i,2,2,ink);
        }
        for(int i=0;i<5;++i)box(c,x+24+i,y+7+i,2,2,ink);
        box(c,x+7,y+26,2,5,ink);box(c,x+9,y+29,4,2,ink);
        box(c,x+21,y+30,11,2,C_DIM);
        break;
    case HOME_MORE:
        for(int i=0;i<4;++i)
            bw_visual_stroke_rect(c,x+5+(i%2)*15,y+4+(i/2)*15,11,11,3,ink);
        break;
    default: break;
    }
}

static void home_icon(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t neutral=C_GOLD,accent=C_GOLD;
    if(action==HOME_NEW || action==HOME_SIGN){neutral=0xb596u;accent=C_GREEN;}
    if(action==HOME_ADDRESSES){neutral=C_DIM;accent=C_BLUE;}
    if(action==HOME_MORE){neutral=C_DIM;accent=C_DIM;}
    launcher_tinted_icon(c,action,x,y,home_icon_shape,neutral,accent);
}

static void draw_home_tiles(const bw_wallet_canvas *c) {
    for(enum home_action action=HOME_NEW;action<HOME_LOCK;++action) {
        const home_tile *t=&home_tiles[action];
        launcher_tile(c,t,home_icon,(unsigned)action);
    }
    const home_tile *lock=&home_tiles[HOME_LOCK];
    const char *label=tile_text(lock->label);
    int text_width=bw_visual_width(label,15);
    int left=lock->x+(lock->w-(18+10+text_width))/2,top=lock->y+13;
    bw_visual_round_rect(c,lock->x,lock->y,lock->w,lock->h,12,lock->background);
    bw_visual_stroke_rect(c,lock->x,lock->y,lock->w,lock->h,12,C_EDGE);
    bw_visual_round_rect(c,left+4,top+2,10,13,5,lock->ink);
    bw_visual_round_rect(c,left+6,top+4,6,10,3,lock->background);
    bw_visual_round_rect(c,left,top+11,18,12,3,lock->ink);
    box(c,left+8,top+15,2,4,lock->background);
    bw_visual_text(c,left+28,lock->y+(lock->h-15)/2,label,15,C_WHITE);
}

static void more_icon_shape(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t ink=C_GOLD;
    switch(action) {
    case MORE_NAME:
        bw_visual_stroke_rect(c,x+3,y+6,30,23,4,ink);
        box(c,x+8,y+12,14,2,ink);box(c,x+8,y+18,10,2,ink);
        box(c,x+25,y+12,2,11,C_WHITE);break;
    case MORE_RECOGNITION:
        bw_visual_round_rect(c,x+5,y+3,26,30,6,ink);
        bw_visual_round_rect(c,x+7,y+5,22,25,4,C_PANEL);
        for(int i=0;i<5;++i)box(c,x+10+i,y+16+i,2,2,ink);
        for(int i=0;i<10;++i)box(c,x+14+i,y+20-i,2,2,ink);
        break;
    case MORE_DELETE:
        box(c,x+8,y+9,20,3,ink);box(c,x+14,y+5,8,3,ink);
        bw_visual_stroke_rect(c,x+10,y+13,16,19,2,ink);
        box(c,x+15,y+17,1,11,ink);
        box(c,x+20,y+17,1,11,ink);break;
    case MORE_FIRMWARE:
        bw_visual_round_rect(c,x+6,y+6,24,24,3,ink);
        bw_visual_round_rect(c,x+8,y+8,20,20,2,C_PANEL);
        bw_visual_stroke_rect(c,x+13,y+13,10,10,1,ink);
        for(int i=0;i<3;++i) {
            box(c,x+10+i*7,y+2,2,4,ink);box(c,x+10+i*7,y+30,2,4,ink);
            box(c,x+2,y+10+i*7,4,2,ink);box(c,x+30,y+10+i*7,4,2,ink);
        }break;
    case MORE_DIAGNOSTICS:
        box(c,x+4,y+30,29,1,C_DIM);
        for(int i=0;i<4;++i) {
            int height=8+((i*7)%17);
            bw_visual_stroke_rect(c,x+5+i*8,y+27-height,4,height,1,ink);
        }
        break;
    case MORE_PHRASE:
        bw_visual_stroke_rect(c,x+3,y+8,30,23,4,ink);
        for(int i=0;i<3;++i) {
            box(c,x+9+i*7,y+16,3,3,ink);
            box(c,x+10+i*7,y+14,1,7,ink);
        }
        box(c,x+10,y+25,16,1,C_DIM);break;
    }
}

static void more_icon(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t neutral=C_GOLD,accent=C_GOLD;
    if(action==MORE_NAME || action==MORE_FIRMWARE){neutral=C_DIM;accent=C_BLUE;}
    if(action==MORE_RECOGNITION || action==MORE_DIAGNOSTICS){neutral=0xb596u;accent=C_GREEN;}
    if(action==MORE_DELETE){neutral=0xb596u;accent=C_RED;}
    launcher_tinted_icon(c,action,x,y,more_icon_shape,neutral,accent);
}

static void source_icon_shape(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t ink=C_GOLD;
    if(action!=1u) {
        int size=action==0u?24:20;
        bw_visual_stroke_rect(c,x+4,y+6,size,size,3,ink);
        for(int i=0;i<3;++i) {
            box(c,x+8+i*6,y+3,2,3,ink);
            box(c,x+1,y+10+i*6,3,2,ink);
        }
        box(c,x+10,y+12,3,3,ink);box(c,x+17,y+18,3,3,ink);
        box(c,x+10,y+24,3,2,ink);
        if(action==0u) {
            for(int i=0;i<3;++i) {
                box(c,x+8+i*6,y+30,2,3,ink);
                box(c,x+28,y+10+i*6,3,2,ink);
            }
        }
    }
    if(action!=0u) {
        int dx=action==1u?5:18,dy=action==1u?4:17,size=action==1u?27:18;
        bw_visual_round_rect(c,x+dx,y+dy,size,size,4,C_PANEL);
        bw_visual_stroke_rect(c,x+dx,y+dy,size,size,4,ink);
        box(c,x+dx+4,y+dy+4,3,3,ink);
        box(c,x+dx+size-7,y+dy+size-7,3,3,ink);
        if(action==1u) {
            box(c,x+dx+size-7,y+dy+4,3,3,ink);
            box(c,x+dx+4,y+dy+size-7,3,3,ink);
            box(c,x+dx+12,y+dy+12,3,3,ink);
        }
    }
}

static void source_icon(const bw_wallet_canvas *c,unsigned action,int x,int y) {
    uint16_t neutral=action==1u?C_GOLD:action==0u?C_DIM:0xb596u;
    uint16_t accent=action==1u?C_GOLD:action==0u?C_BLUE:C_GREEN;
    launcher_tinted_icon(c,action,x,y,source_icon_shape,neutral,accent);
}

static void draw_more_tiles(const bw_wallet_canvas *c,bool phrase_available) {
    unsigned count=phrase_available?MORE_DONATION:MORE_PHRASE;
    for(unsigned action=0;action<count;++action)
    {
        launcher_tile(c,&more_tiles[action],more_icon,action);
    }
    button(c,more_tiles[MORE_DONATION].x,more_tiles[MORE_DONATION].y,
           more_tiles[MORE_DONATION].w,more_tiles[MORE_DONATION].h,bwt_ui_text("SPENDE","DONATE"),C_PANEL);
    button(c,16,394,288,50,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
}

static void draw_source_tiles(const bw_wallet_canvas *c) {
    for(unsigned action=0;action<3u;++action)
        launcher_tile(c,&source_tiles[action],source_icon,action);
}

#if defined(BWT_SD_PUBLIC_EXPORT)
static void export_choice(const bw_wallet_canvas *c,int x,int w,bool sd) {
    uint16_t fill=sd?C_GREEN:C_PANEL,ink=sd?C_BG:C_GOLD;
    bw_visual_round_rect(c,x,330,w,54,9,fill);
    bw_visual_stroke_rect(c,x,330,w,54,9,sd?C_GREEN:C_EDGE);
    if(sd) {
        bw_visual_round_rect(c,x+10,342,23,27,2,ink);
        box(c,x+13,345,4,6,fill);box(c,x+19,345,4,6,fill);
        box(c,x+25,345,4,6,fill);
    } else {
        box(c,x+20,343,3,19,ink);box(c,x+15,350,3,4,ink);
        box(c,x+25,350,3,4,ink);
        box(c,x+17,362,9,3,ink);box(c,x+20,339,3,4,ink);
    }
    bw_visual_text(c,x+40,349,sd?"microSD":"USB",15,C_WHITE);
}
#endif
static void number(char *out,uint32_t n) {
    char tmp[11]; unsigned i=0,j;
    do { tmp[i++]=(char)('0'+n%10u); n/=10u; } while(n && i<10);
    for(j=0;j<i;j++) out[j]=tmp[i-1-j];
    out[i]=0;
}
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
static void hex32(char out[11],uint32_t value) {
    static const char digits[]="0123456789ABCDEF";
    unsigned i;
    out[0]='0';out[1]='x';
    for(i=0;i<8u;++i)out[2u+i]=digits[(value>>(28u-4u*i))&15u];
    out[10]=0;
}
#endif
static void wipe_entry(bw_wallet_hd_ui *u) {
    volatile char *p=u->entry; unsigned i;
    for(i=0;i<sizeof u->entry;i++)p[i]=0;
    u->entry_len=0;
}
static void wipe_name_entry(bw_wallet_hd_ui *u) {
    volatile char *p=u->name_entry; unsigned i;
    for(i=0;i<sizeof u->name_entry;i++)p[i]=0;
    u->name_bytes=0;u->name_glyphs=0;
}
static void wipe_vault_input(bw_wallet_hd_ui *u);
static void wipe_vault_first(bw_wallet_hd_ui *u);
static bool ui_ready(const bw_wallet_session *s);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
static void clear_manage(bw_wallet_hd_ui *u) {
    bw_entropy_clear(u->manage_text,sizeof u->manage_text);
    u->manage_action=0;u->manage_started_ms=0;u->manage_seen_ms=0;
    u->manage_presented=false;
}
static bool manage_live(void *context,uint32_t now) {
    bw_wallet_hd_ui *u=(bw_wallet_hd_ui *)context;
    return u && u->session && ui_ready(u->session) &&
        (u->page==BW_HDUI_MANAGE_PASSWORD || u->page==BW_HDUI_MANAGE_BUSY) &&
        u->manage_action>=BW_STORAGE_MANAGE_NAME &&
        u->manage_action<=BW_STORAGE_MANAGE_PASSPHRASE_CLEAR &&
        (!bw_storage_manage_active() ||
         bw_storage_manage_matches(u->manage_action,
             u->manage_action<=BW_STORAGE_MANAGE_RECOGNITION?u->manage_text:NULL)) &&
         (uint32_t)(now-u->manage_started_ms)<90000u;
}
static bool manage_gate_page(const bw_wallet_hd_ui *u) {
    return u->page==BW_HDUI_PHRASE_STORAGE || u->page==BW_HDUI_MANAGE_PHRASE ||
        u->page==BW_HDUI_MANAGE_PASSWORD ||
        u->page==BW_HDUI_MANAGE_BUSY || u->page==BW_HDUI_MANAGE_RESULT ||
        (bw_storage_status()==BW_STORAGE_READY &&
         (u->page==BW_HDUI_NAME || u->page==BW_HDUI_RECOGNITION ||
          u->page==BW_HDUI_DELETE_CONFIRM));
}
#endif
static bool signing_keyboard(const bw_wallet_hd_ui *u) {
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING && defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    return u->page==BW_HDUI_SIGNING &&
        (u->sign_phase==BW_HD_SIGN_PASSWORD || u->sign_phase==BW_HD_SIGN_PHRASE);
#else
    (void)u;return false;
#endif
}
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
static bool ui_ready(const bw_wallet_session *s);
static void wipe_sign(bw_wallet_hd_ui *u) {
    bw_entropy_clear(&u->sign_review,sizeof u->sign_review);
    wipe_vault_input(u);wipe_vault_first(u);u->sign_credentials_ready=false;
    u->sign_seen=0;u->sign_page=0;u->sign_request=false;
    u->sign_busy_presented=false;u->sign_phase=BW_HD_SIGN_IDLE;
}
static void decimal64(char out[24],uint64_t value) {
    char reverse[21];unsigned length=0;
    do {reverse[length++]=(char)('0'+value%10u);value/=10u;}
    while(value && length<20u);
    for(unsigned i=0;i<length;++i)out[i]=reverse[length-1u-i];
    out[length]=0;
}
static void sat_text(char out[32],uint64_t value) {
    char digits[24];
    decimal64(digits,value);
    size_t n=strlen(digits),at=0;
    for(size_t i=0;i<n;++i) {
        if(i && (n-i)%3u==0u)out[at++]=bwt_ui_is_english()?',':'.';
        out[at++]=digits[i];
    }
    memcpy(out+at," SAT",5u);
}
static void btc_text(char out[28],uint64_t sat) {
    decimal64(out,sat/UINT64_C(100000000));
    size_t length=strlen(out);
    out[length++]=bwt_ui_text(",", ".")[0];
    uint32_t fraction=(uint32_t)(sat%UINT64_C(100000000));
    uint32_t divisor=10000000u;
    for(unsigned i=0;i<8u;++i) {
        out[length++]=(char)('0'+fraction/divisor);
        fraction%=divisor;
        divisor/=10u;
    }
    memcpy(out+length," BTC",5u);
}
static bool sign_review_valid(const bwt_psbt_review *r) {
    if(!r || !r->output_count || r->output_count>BWT_PSBT_MAX_OUTPUTS)return false;
    uint64_t total=0,change=0;
    for(unsigned i=0;i<r->output_count;++i) {
        const bwt_psbt_output_review *o=&r->outputs[i];
        bool terminated=false;
        for(unsigned j=0;j<sizeof o->address;++j)
            if(!o->address[j]){terminated=j>0;break;}
        if(!terminated || o->kind>BWT_PSBT_CHANGE || UINT64_MAX-total<o->value_sat)
            return false;
        total+=o->value_sat;
        if(o->kind==BWT_PSBT_CHANGE)change+=o->value_sat;
    }
    return change==r->change_sat && total-change==r->recipient_sat &&
        total==r->output_sat && r->input_sat>=r->output_sat &&
        r->fee_sat==r->input_sat-r->output_sat;
}
bool bw_wallet_hd_ui_sign_review(bw_wallet_hd_ui *u,const bwt_psbt_review *r) {
    if(!u || !u->session || !ui_ready(u->session) ||
        u->page!=BW_HDUI_SIGNING || u->sign_phase!=BW_HD_SIGN_WAIT_UPLOAD ||
        !sign_review_valid(r))return false;
    if(r!=&u->sign_review) {
        bw_entropy_clear(&u->sign_review,sizeof u->sign_review);
        memcpy(&u->sign_review,r,sizeof *r);
    }
    u->sign_seen=0;u->sign_page=0;u->sign_request=false;
    u->sign_busy_presented=false;
    u->sign_phase=BW_HD_SIGN_REVIEW;
    u->require_release=true;u->release_polls=0;u->dirty=true;
    return true;
}
void bw_wallet_hd_ui_sign_phase(bw_wallet_hd_ui *u,bw_hd_sign_phase phase) {
    if(!u || u->page!=BW_HDUI_SIGNING || phase>BW_HD_SIGN_PASSWORD)return;
    if(phase==BW_HD_SIGN_REVIEW && !sign_review_valid(&u->sign_review))return;
    if(phase!=u->sign_phase){u->vault_revealed=false;u->vault_view_start=0;}
    if(phase==BW_HD_SIGN_IDLE || phase==BW_HD_SIGN_WAIT_UPLOAD ||
       phase==BW_HD_SIGN_RESULT || phase==BW_HD_SIGN_DONE ||
       phase==BW_HD_SIGN_ERROR)wipe_sign(u);
    u->sign_phase=phase;
    if(phase==BW_HD_SIGN_BUSY)u->sign_busy_presented=false;
    u->require_release=true;u->release_polls=0;u->dirty=true;
}
#endif
static void wipe_vault_input(bw_wallet_hd_ui *u) {
    volatile char *p=u->vault_input;
    for(unsigned i=0;i<sizeof u->vault_input;++i)p[i]=0;
    u->vault_len=0;u->vault_revealed=false;u->vault_view_start=0;
}
static void wipe_vault_first(bw_wallet_hd_ui *u) {
    volatile char *p=u->vault_first;
    for(unsigned i=0;i<sizeof u->vault_first;++i)p[i]=0;
    u->vault_first_len=0;
}
static bool ui_ready(const bw_wallet_session *s) {
    return s && s->core && s->core->state==BW_WALLET_READY &&
           s->core->initialized && s->core->boot.usb_disabled &&
           s->core->boot.boundary_readback_ok;
}
static bool management_read_only(const bw_wallet_session *s) {
    if(!s->public_only)return false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(bw_storage_status()==BW_STORAGE_READY)return false;
#endif
    return true;
}
static bool has_recognition(bw_wallet_session *s) {
    char word[33];bool present=bw_session_recognition(s,word,sizeof word) && word[0];
    bw_entropy_clear(word,sizeof word);return present;
}
static void page(bw_wallet_hd_ui *u,bw_hd_ui_page p) {
    if(u->page!=p) {
        if(p==BW_HDUI_DONATION)u->donation_index=0u;
#if defined(BWT_SD_PUBLIC_EXPORT)
        u->export_presented=false;
        if(p!=BW_HDUI_EXPORT) {u->export_sd=false;u->sd_status=BW_SD_WAIT;u->sd_directory[0]=0;}
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if((u->page==BW_HDUI_MANAGE_PASSWORD || u->page==BW_HDUI_MANAGE_BUSY) &&
           p!=BW_HDUI_MANAGE_PASSWORD && p!=BW_HDUI_MANAGE_BUSY)
            bw_storage_manage_cancel();
        if(p!=BW_HDUI_MANAGE_PHRASE && p!=BW_HDUI_MANAGE_PASSWORD && p!=BW_HDUI_MANAGE_BUSY &&
           p!=BW_HDUI_MANAGE_RESULT)clear_manage(u);
        u->manage_presented=false;
        u->update_request=false;u->update_presented=false;u->update_opened_ms=0;
#endif
        if(u->page==BW_HDUI_DIAGNOSTICS) {
            u->diagnostics_request=false;u->diagnostics_presented=false;
        }
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(u->page==BW_HDUI_SIGNING)wipe_sign(u);
#endif
        bool keep_first=u->page==BW_HDUI_PASSPHRASE_ENTER && p==BW_HDUI_PASSPHRASE_CONFIRM;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        keep_first=keep_first || (u->page==BW_HDUI_VAULT_CREATE && p==BW_HDUI_VAULT_CONFIRM) ||
            (u->page==BW_HDUI_MANAGE_PHRASE && p==BW_HDUI_MANAGE_PASSWORD);
#endif
        wipe_vault_input(u);
        if(!keep_first)wipe_vault_first(u);
        u->vault_mismatch=false;
        u->phrase_symbols=false;u->phrase_overflow=false;
        wipe_entry(u); wipe_name_entry(u); u->page=p; u->require_release=true;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(p==BW_HDUI_SIGNING){wipe_sign(u);u->sign_phase=BW_HD_SIGN_WAIT_UPLOAD;}
#endif
        if(p==BW_HDUI_NAME || p==BW_HDUI_RECOGNITION)u->name_lower=false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(p==BW_HDUI_FIRMWARE)u->firmware_page=0;
#endif
        u->release_polls=0; u->dirty=true;
    }
}
void bw_wallet_hd_ui_wipe(bw_wallet_hd_ui *u) {
    if(!u)return;
    u->diagnostics_request=false;u->diagnostics_presented=false;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    wipe_sign(u);
#endif
    wipe_vault_input(u);wipe_vault_first(u);u->vault_mismatch=false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_storage_manage_cancel();clear_manage(u);
    u->update_request=false;u->update_presented=false;u->update_opened_ms=0;
#endif
    u->phrase_symbols=false;u->phrase_overflow=false;
    wipe_entry(u); wipe_name_entry(u); u->require_release=true; u->release_polls=0;
    u->dirty=true;
}
void bw_wallet_hd_ui_init(bw_wallet_hd_ui *u,bw_wallet_session *s,uint32_t now) {
    if(!u)return;
    ui_english=0; /* Choose on every power-up; no safe preference store exists. */
    memset(u,0,sizeof *u); u->session=s; u->started_ms=now;
    u->page=BW_HDUI_BOOT; u->require_release=true;
    u->observed_core=s && s->core ? s->core->state:BW_WALLET_BLOCKED;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    u->observed_storage=bw_storage_status();
    u->observed_progress=bw_storage_progress();
#endif
    u->dirty=true;
}
static bw_hd_ui_page core_page(bw_wallet_hd_ui *u) {
    bw_wallet_state st=u->session->core->state;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(bw_storage_status()==BW_STORAGE_ERROR &&
       bw_storage_last_error()!=BW_VAULT_DENIED)return BW_HDUI_VAULT_ERROR;
#endif
    if(st==BW_WALLET_BLOCKED)return BW_HDUI_BLOCKED;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(bw_storage_auth_wait_ms(u->session->core->last_now_ms))return BW_HDUI_AUTH_WAIT;
    switch(bw_storage_status()) {
    case BW_STORAGE_LOCKED:return BW_HDUI_VAULT_OPEN;
    case BW_STORAGE_MANAGING:return BW_HDUI_MANAGE_BUSY;
    case BW_STORAGE_BUSY:return BW_HDUI_VAULT_BUSY;
    case BW_STORAGE_ERROR:return BW_HDUI_VAULT_ERROR;
    case BW_STORAGE_PIN_REQUIRED:
        return st==BW_WALLET_READY?BW_HDUI_VAULT_BUSY:BW_HDUI_PIN;
    case BW_STORAGE_EMPTY:
        if(st==BW_WALLET_READY && u->session->has_wallet &&
           u->session->backup_checked &&
           u->session->phase==BW_SESSION_WALLET_READY)
            return u->import_pending_new?BW_HDUI_IMPORT_VERIFY:BW_HDUI_VAULT_CREATE;
        break;
    case BW_STORAGE_READY:break;
    }
#endif
    if(st!=BW_WALLET_READY)return BW_HDUI_PIN;
    if(u->session->phase==BW_SESSION_PASSPHRASE_REQUIRED)
        return BW_HDUI_PASSPHRASE_UNLOCK;
    if(u->session->phase==BW_SESSION_RECOVERY_PASSPHRASE_CHOICE)
        return BW_HDUI_PASSPHRASE_CHOICE;
    if(u->import_pending_new && u->session->has_wallet &&
       u->session->phase==BW_SESSION_WALLET_READY)return BW_HDUI_IMPORT_VERIFY;
    if(u->session->has_wallet && !u->recognition_acknowledged &&
       has_recognition(u->session))return BW_HDUI_RECOGNITION_SHOW;
    return BW_HDUI_HOME;
}
static void accept_pin(bw_wallet_hd_ui *u,uint32_t now) {
    bw_wallet_core *c=u->session->core; bw_wallet_result r=BW_WALLET_DENIED;
    if(c->state==BW_WALLET_PIN_NEW)
        r=bw_wallet_local_pin_begin(c,u->entry,u->entry_len,now);
    else if(c->state==BW_WALLET_PIN_CONFIRM)
        r=bw_wallet_local_pin_confirm(c,u->entry,u->entry_len,now);
    else if(c->state==BW_WALLET_LOCKED)
        r=bw_wallet_local_unlock(c,u->entry,u->entry_len,now);
    wipe_entry(u);
    if(r==BW_WALLET_OK && c->state==BW_WALLET_READY)page(u,core_page(u));
    u->dirty=true;
}
static void keyboard(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    static const char *rows[4]={"ABCDEFG","HIJKLMN","OPQRSTU","VWXYZ"};
    if(y>=216 && y<368) {
        unsigned row=(y-216u)/38u,col=(x-12u)/42u;
        if(x>=12 && col<strlen(rows[row]) && u->entry_len<4) {
            u->entry[u->entry_len++]=(char)(rows[row][col]+('a'-'A'));
            u->entry[u->entry_len]=0; u->dirty=true;
        }
        return;
    }
    if(y>=380 && y<426) {
        if(x<108) { if(u->entry_len)u->entry[--u->entry_len]=0;u->dirty=true; }
        else if(x>210) {
            bw_session_result r;
            if(u->page==BW_HDUI_CHALLENGE)
                r=bw_session_local_backup_answer(u->session,u->entry,u->entry_len,now);
            else r=bw_session_local_recovery_word(u->session,u->entry,u->entry_len,now);
            u->last_result=r; wipe_entry(u); u->dirty=true;
            if(r==BW_SESSION_OK && u->session->phase==BW_SESSION_WALLET_READY)
                page(u,core_page(u));
            else if(r==BW_SESSION_OK &&
                    u->session->phase==BW_SESSION_RECOVERY_PASSPHRASE_CHOICE)
                page(u,BW_HDUI_PASSPHRASE_CHOICE);
            else if(r==BW_SESSION_FAILED && u->session->phase==BW_SESSION_EMPTY)
                page(u,BW_HDUI_HOME);
        }
    }
}
static const char *const name_keys[48]={
    "A","B","C","D","E","F","G","H",
    "I","J","K","L","M","N","O","P",
    "Q","R","S","T","U","V","W","X",
    "Y","Z","0","1","2","3","4","5",
    "6","7","8","9","-","_","."," ",
    "Ä","Ö","Ü","ä","ö","ü","ß","Aa"
};
static void name_key(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    if(y>=159 && y<375 && x<320) {
        unsigned row=(y-159u)/36u,col=x/40u,idx=row*8u+col;
        if(idx==47u){u->name_lower=!u->name_lower;u->dirty=true;return;}
        if(idx<47u && u->name_glyphs<16u) {
            char lower[2]={0,0};
            const char *key=name_keys[idx]; unsigned len;
            if(idx<26u && u->name_lower){lower[0]=(char)('a'+idx);key=lower;}
            len=(unsigned)strlen(key);
            if(u->name_bytes+len<sizeof u->name_entry &&
               !(idx==39u && u->name_bytes==0)) {
                memcpy(u->name_entry+u->name_bytes,key,len);
                u->name_bytes=(uint8_t)(u->name_bytes+len);
                u->name_entry[u->name_bytes]=0;u->name_glyphs++;
                bw_session_local_activity(u->session,now);u->dirty=true;
            }
        }
    } else if(y>=387 && y<433) {
        if(x<100) {
            if(u->name_bytes) {
                unsigned pos=u->name_bytes-1u;
                while(pos && ((unsigned char)u->name_entry[pos]&0xc0u)==0x80u)pos--;
                memset(u->name_entry+pos,0,u->name_bytes-pos);
                u->name_bytes=(uint8_t)pos;u->name_glyphs--;
                bw_session_local_activity(u->session,now);u->dirty=true;
            }
        } else if(x>=118 && x<320 && u->name_bytes) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
            if(bw_storage_status()==BW_STORAGE_READY) {
                u->manage_action=u->page==BW_HDUI_RECOGNITION?
                    BW_STORAGE_MANAGE_RECOGNITION:BW_STORAGE_MANAGE_NAME;
                memcpy(u->manage_text,u->name_entry,sizeof u->manage_text);
                u->manage_started_ms=now;u->manage_seen_ms=now;
                page(u,BW_HDUI_MANAGE_PASSWORD);return;
            }
#endif
            u->last_result=u->page==BW_HDUI_RECOGNITION?
                bw_session_local_set_recognition(u->session,u->name_entry,
                                                  u->name_bytes,now):
                bw_session_local_set_name(u->session,u->name_entry,
                                           u->name_bytes,now);
            if(u->last_result==BW_SESSION_OK) {
                if(u->page==BW_HDUI_RECOGNITION)u->recognition_acknowledged=true;
                page(u,BW_HDUI_MORE);
            }
            else u->dirty=true;
        }
    } else if(y>=441){page(u,BW_HDUI_MORE);}
}
/* All local secret keyboards share the same bounded, Secure-only field view. */
static void secret_view_tail(bw_wallet_hd_ui *u) {
    if(!u->vault_len)u->vault_revealed=false;
    u->vault_view_start=u->vault_len>24u?(uint8_t)(u->vault_len-24u):0u;
}
static bool secret_view_touch(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    if(x>=232u && x<308u && y>=129u && y<158u && u->vault_len) {
        u->vault_revealed=!u->vault_revealed;
        secret_view_tail(u);
    } else if(x>=17u && x<225u && y>=129u && y<150u &&
              u->vault_revealed && u->vault_len>24u) {
        u->vault_view_start=u->vault_view_start>24u?
            (uint8_t)(u->vault_view_start-24u):
            u->vault_view_start?0u:(uint8_t)(u->vault_len-24u);
    } else return false;
    if(u->session->core->state==BW_WALLET_READY)
        bw_session_local_activity(u->session,now);
    u->dirty=true;return true;
}
static void secret_view_draw(const bw_wallet_hd_ui *u,const bw_wallet_canvas *c) {
    char visible[27];unsigned count=u->vault_len,start=0,lead=0;
    if(count>24u) {
        start=u->vault_revealed?u->vault_view_start:count-24u;
        if(start>u->vault_len-24u)start=u->vault_len-24u;
        if(start){visible[0]='<';lead=1u;}
        count=24u;
    }
    if(u->vault_revealed)memcpy(visible+lead,u->vault_input+start,count);
    else memset(visible+lead,'*',count);
    visible[lead+count]=start+count<u->vault_len?'>':'_';
    visible[lead+count+1u]=0;
    small(c,17,132,visible,C_GOLD);
    if(u->vault_revealed) {
        /* Raised dots identify spaces at their exact character positions. */
        for(unsigned j=0;j<count;++j)
            if(u->vault_input[start+j]==' ')
                box(c,17+(int)(lead+j)*8+3,136,2,2,C_GOLD);
    }
    button(c,232,129,76,29,u->vault_revealed?
           bwt_ui_text("AUS","HIDE"):bwt_ui_text("ZEIGEN","SHOW"),C_EDGE);
    bw_entropy_clear(visible,sizeof visible);
}
static const char *secret_view_hint(const bw_wallet_hd_ui *u) {
    if(!u->vault_revealed)return NULL;
    return u->vault_len>24u?
        bwt_ui_text("PUNKT=LEER / TEXT ANTIPPEN","DOT=SPACE / TAP TEXT"):
        bwt_ui_text("PUNKT = LEERZEICHEN","DOT = SPACE");
}
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
static const char *const vault_keys[41]={
    "A","B","C","D","E","F","G","H",
    "I","J","K","L","M","N","O","P",
    "Q","R","S","T","U","V","W","X",
    "Y","Z","0","1","2","3","4","5",
    "6","7","8","9","-","_",".","SP","Aa"
};
static void vault_key(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    if(secret_view_touch(u,x,y,now))return;
    if(y>=168 && y<372 && x<320) {
        unsigned row=(y-168u)/34u,col=x/40u,idx=row*8u+col;
        if(idx==40u){u->vault_lower=!u->vault_lower;u->dirty=true;return;}
        if(idx<40u && u->vault_len<BW_VAULT_PASSPHRASE_MAX) {
            char ch=idx<26u?(char)((u->vault_lower?'a':'A')+idx):
                idx<36u?(char)('0'+idx-26u):
                idx==36u?'-':idx==37u?'_':idx==38u?'.':' ';
            u->vault_input[u->vault_len++]=ch;
            u->vault_input[u->vault_len]=0;secret_view_tail(u);u->dirty=true;
            if(u->session->core->state==BW_WALLET_READY)
                bw_session_local_activity(u->session,now);
        }
        return;
    }
    if(y>=389 && y<431) {
        if(x<100) {
            if(u->vault_len)u->vault_input[--u->vault_len]=0;
            secret_view_tail(u);
            u->dirty=true;return;
        }
        if(x>=118 && x<316 && u->vault_len>=BW_VAULT_PASSPHRASE_MIN) {
            if(u->session->core->state==BW_WALLET_READY)
                bw_session_local_activity(u->session,now);
            if(u->page==BW_HDUI_VAULT_OPEN) {
                bool started=bw_storage_open(u->vault_input,u->vault_len,now);
                wipe_vault_input(u);
                if(started)page(u,BW_HDUI_VAULT_BUSY);
                else u->vault_mismatch=true;
            } else if(u->page==BW_HDUI_VAULT_CREATE) {
                memcpy(u->vault_first,u->vault_input,u->vault_len);
                u->vault_first_len=u->vault_len;
                page(u,BW_HDUI_VAULT_CONFIRM);
            } else if(u->page==BW_HDUI_VAULT_CONFIRM) {
                unsigned diff=(unsigned)(u->vault_len^u->vault_first_len);
                for(unsigned i=0;i<BW_VAULT_PASSPHRASE_MAX;++i)
                    diff|=(unsigned char)u->vault_input[i]^
                          (unsigned char)u->vault_first[i];
                if(diff) {page(u,BW_HDUI_VAULT_CREATE);u->vault_mismatch=true;}
                else {
                    bool started=bw_storage_create(u->vault_input,u->vault_len,now);
                    page(u,started?BW_HDUI_VAULT_BUSY:BW_HDUI_VAULT_CREATE);
                    if(!started)u->vault_mismatch=true;
                }
            }
            u->dirty=true;
        }
    } else if(y>=441 && y<477) {
        wipe_vault_input(u);wipe_vault_first(u);
        if(u->page==BW_HDUI_VAULT_CONFIRM)page(u,BW_HDUI_VAULT_CREATE);
        u->vault_mismatch=false;u->dirty=true;
    }
}
#endif
/* Full printable ASCII repertoire. No trimming, case folding or UTF-8 coercion.
 * ASCII is already NFKD; other BIP39 passphrase alphabets are not supported. */
static char phrase_character(const bw_wallet_hd_ui *u,unsigned idx) {
    static const char symbols[]="!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~";
    if(u->phrase_symbols) {
        if(idx<sizeof symbols-1u)return symbols[idx];
        if(idx==32u)return ' ';
    } else {
        if(idx<26u)return (char)((u->vault_lower?'a':'A')+idx);
        if(idx<36u)return (char)('0'+idx-26u);
        if(idx==36u)return ' ';
    }
    return 0;
}
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
static void manage_key(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    if(secret_view_touch(u,x,y,now))return;
    if(y>=168u && y<372u && x<320u) {
        unsigned idx=((y-168u)/34u)*8u+x/40u;
        if(x%40u<3u || x%40u>=39u || (y-168u)%34u>=30u)return;
        if((!u->phrase_symbols && idx==38u) || (u->phrase_symbols && idx==33u))
            u->phrase_symbols=!u->phrase_symbols;
        else if(!u->phrase_symbols && idx==37u)u->vault_lower=!u->vault_lower;
        else {
            char ch=phrase_character(u,idx);
            if(ch && u->vault_len<BW_VAULT_PASSPHRASE_MAX) {
                u->vault_input[u->vault_len++]=ch;u->vault_input[u->vault_len]=0;
                secret_view_tail(u);
            } else if(ch)u->phrase_overflow=true;
        }
        bw_session_local_activity(u->session,now);u->dirty=true;return;
    }
    if(y>=389u && y<431u) {
        if(x>=4u && x<100u) {
            if(u->vault_len)u->vault_input[--u->vault_len]=0;
            secret_view_tail(u);
            u->phrase_overflow=false;u->dirty=true;return;
        }
        if(x<118u || x>=316u || u->vault_len<BW_VAULT_PASSPHRASE_MIN ||
           u->phrase_overflow || !u->manage_presented)return;
        u->manage_seen_ms=now;
        bool started;
        if(u->manage_action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE ||
           u->manage_action==BW_STORAGE_MANAGE_PASSPHRASE_CLEAR) {
            bool save=u->manage_action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE;
            started=bw_storage_manage_passphrase_begin(save,save?u->vault_first:NULL,
                save?u->vault_first_len:0,u->vault_input,u->vault_len,now,manage_live,u);
        } else {
            started=bw_storage_manage_begin(u->manage_action,
                u->manage_action==BW_STORAGE_MANAGE_DELETE?NULL:u->manage_text,
                u->vault_input,u->vault_len,now,manage_live,u);
        }
        wipe_vault_input(u);wipe_vault_first(u);
        if(started)page(u,BW_HDUI_MANAGE_BUSY);
        else if(u->manage_action==BW_STORAGE_MANAGE_PASSPHRASE_SAVE)page(u,BW_HDUI_PHRASE_STORAGE);
        else {u->vault_mismatch=true;u->dirty=true;}
        return;
    }
    if(y>=441u && y<477u)page(u,BW_HDUI_MORE);
}
#endif
static void phrase_key(bw_wallet_hd_ui *u,uint16_t x,uint16_t y,uint32_t now) {
    if(secret_view_touch(u,x,y,now))return;
    if(y>=168u && y<372u && x<320u) {
        unsigned idx=((y-168u)/34u)*8u+x/40u;
        /* Match the drawn key, including its horizontal/vertical gaps. */
        if(x%40u<3u || x%40u>=39u || (y-168u)%34u>=30u)return;
        if((!u->phrase_symbols && idx==38u) || (u->phrase_symbols && idx==33u)) {
            u->phrase_symbols=!u->phrase_symbols;
        } else if(!u->phrase_symbols && idx==37u) {
            u->vault_lower=!u->vault_lower;
        } else {
            char ch=phrase_character(u,idx);
            if(ch && u->vault_len<128u) {
                u->vault_input[u->vault_len++]=ch;u->vault_input[u->vault_len]=0;
                secret_view_tail(u);
            } else if(ch)u->phrase_overflow=true;
        }
        bw_session_local_activity(u->session,now);u->dirty=true;return;
    }
    if(y>=389u && y<431u) {
        if(x>=4u && x<100u) {
            if(u->vault_len)u->vault_input[--u->vault_len]=0;
            secret_view_tail(u);
            u->phrase_overflow=false;
            bw_session_local_activity(u->session,now);u->dirty=true;return;
        }
        if(x<118u || x>=316u || !u->vault_len || u->phrase_overflow)return;
        bw_session_local_activity(u->session,now);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(u->page==BW_HDUI_MANAGE_PHRASE) {
            wipe_vault_first(u);memcpy(u->vault_first,u->vault_input,u->vault_len);
            u->vault_first_len=u->vault_len;page(u,BW_HDUI_MANAGE_PASSWORD);return;
        }
#endif
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING && defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(signing_keyboard(u)) {
            if(u->sign_phase==BW_HD_SIGN_PHRASE) {
                wipe_vault_first(u);
                memcpy(u->vault_first,u->vault_input,u->vault_len);
                u->vault_first_len=u->vault_len;
                wipe_vault_input(u);u->phrase_symbols=false;
                bw_wallet_hd_ui_sign_phase(u,BW_HD_SIGN_PASSWORD);
            } else if(u->vault_len>=BW_VAULT_PASSPHRASE_MIN) {
                u->sign_credentials_ready=true;
            }
            u->dirty=true;return;
        }
#endif
        if(u->page==BW_HDUI_PASSPHRASE_ENTER) {
            memcpy(u->vault_first,u->vault_input,u->vault_len);
            u->vault_first_len=u->vault_len;page(u,BW_HDUI_PASSPHRASE_CONFIRM);
        } else {
            bool opening=u->page==BW_HDUI_PASSPHRASE_UNLOCK;
            unsigned diff=0;
            if(!opening) {
                diff=(unsigned)(u->vault_len^u->vault_first_len);
                for(unsigned i=0;i<128u;++i)
                    diff|=(unsigned char)u->vault_input[i]^
                          (unsigned char)u->vault_first[i];
            }
            if(diff) {
                page(u,BW_HDUI_PASSPHRASE_ENTER);u->vault_mismatch=true;
            } else {
                u->last_result=opening?
                    bw_session_local_passphrase_unlock(u->session,u->vault_input,u->vault_len,now):
                    bw_session_local_recovery_finish(u->session,u->vault_input,u->vault_len,now);
                if(u->last_result==BW_SESSION_OK) {
                    if(!opening)u->import_pending_new=true;
                    page(u,BW_HDUI_IMPORT_VERIFY);
                } else {
                    wipe_vault_input(u);wipe_vault_first(u);
                    page(u,core_page(u));u->vault_mismatch=true;
                }
            }
        }
        u->dirty=true;
    } else if(y>=441u && y<476u && x>=12u && x<308u) {
        if(signing_keyboard(u))page(u,BW_HDUI_HOME);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        else if(u->page==BW_HDUI_MANAGE_PHRASE)page(u,BW_HDUI_MORE);
#endif
        else if(u->page==BW_HDUI_PASSPHRASE_UNLOCK) {
            bw_wallet_lock(u->session->core);
            bw_session_tick(u->session,now,true);
            page(u,core_page(u));
        } else page(u,BW_HDUI_PASSPHRASE_CHOICE);
    }
}
static void action(bw_wallet_hd_ui *u,uint32_t now,uint16_t x,uint16_t y) {
    bw_wallet_session *s=u->session; bw_wallet_core *c=s->core;
    uint32_t n;
    if(u->page==BW_HDUI_LANGUAGE) {
        if(x>=16u && x<304u && ((y>=170u && y<230u) ||
                                 (y>=258u && y<318u))) {
            ui_english=y>=258u;
            page(u,u->language_return==BW_HDUI_MORE?BW_HDUI_MORE:core_page(u));
        }
        return;
    }
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(u->page==BW_HDUI_VAULT_OPEN || u->page==BW_HDUI_VAULT_CREATE ||
       u->page==BW_HDUI_VAULT_CONFIRM) {
        vault_key(u,x,y,now);return;
    }
    if(u->page==BW_HDUI_VAULT_BUSY || u->page==BW_HDUI_VAULT_ERROR)return;
#endif
    if(c->state!=BW_WALLET_READY && u->page!=BW_HDUI_PIN)return;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(u->page==BW_HDUI_MANAGE_PASSWORD){manage_key(u,x,y,now);return;}
    if(u->page==BW_HDUI_MANAGE_PHRASE){phrase_key(u,x,y,now);return;}
    if(u->page==BW_HDUI_PHRASE_STORAGE) {
        if(!u->manage_presented || !ui_ready(s) || !s->bip39_passphrase_required ||
           x<16u || x>=304u)return;
        bool choose=y>=316u && y<366u;
        bool back=y>=390u && y<440u;
        if(!choose && !back)return;
        if(bw_storage_status()==BW_STORAGE_EMPTY) {
            if(bw_session_local_set_passphrase_storage(s,choose,now))page(u,core_page(u));
        } else if(back)page(u,BW_HDUI_MORE);
        else if(bw_storage_status()==BW_STORAGE_READY && s->public_only) {
            bool saved=s->bip39_passphrase_stored;
            u->manage_action=saved?BW_STORAGE_MANAGE_PASSPHRASE_CLEAR:BW_STORAGE_MANAGE_PASSPHRASE_SAVE;
            u->manage_started_ms=now;u->manage_seen_ms=now;
            page(u,saved?BW_HDUI_MANAGE_PASSWORD:BW_HDUI_MANAGE_PHRASE);
        }
        return;
    }
    if(u->page==BW_HDUI_MANAGE_BUSY)return;
    if(u->page==BW_HDUI_MANAGE_RESULT){if(y>=395u)page(u,BW_HDUI_MORE);return;}
#endif
    if(signing_keyboard(u) || u->page==BW_HDUI_PASSPHRASE_ENTER || u->page==BW_HDUI_PASSPHRASE_CONFIRM ||
       u->page==BW_HDUI_PASSPHRASE_UNLOCK) {
        phrase_key(u,x,y,now);return;
    }
    if(u->page==BW_HDUI_PASSPHRASE_CHOICE) {
        if(x>=16u && x<304u) {
            if(y>=246u && y<296u) {
                u->last_result=bw_session_local_recovery_finish(s,"",0,now);
                if(u->last_result==BW_SESSION_OK) {
                    u->import_pending_new=true;page(u,BW_HDUI_IMPORT_VERIFY);
                } else page(u,core_page(u));
            } else if(y>=310u && y<360u) {
                bw_session_local_activity(s,now);page(u,BW_HDUI_PASSPHRASE_ENTER);
            } else if(y>=408u && y<456u) {
                bw_session_cancel(s);page(u,BW_HDUI_HOME);
            }
        }
        return;
    }
    if(u->page==BW_HDUI_IMPORT_VERIFY) {
        if(x>=16u && x<304u) {
            if(y>=358u && y<408u) {
                bw_session_local_activity(s,now);u->import_pending_new=false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
                if(bw_storage_status()==BW_STORAGE_EMPTY && s->bip39_passphrase_required) {
                    page(u,BW_HDUI_PHRASE_STORAGE);return;
                }
#endif
                page(u,core_page(u));
            } else if(y>=424u && y<472u) {
                if(u->import_pending_new) {
                    u->last_result=bw_session_local_delete_wallet(s,now);
                    u->import_pending_new=false;
                } else {bw_wallet_lock(c);bw_session_tick(s,now,true);}
                page(u,core_page(u));
            }
        }
        return;
    }
    if(u->page==BW_HDUI_PIN) {
        if(y>=190 && y<346) {
            unsigned row=(y-190u)/52u,col=x/106u;
            if(col<3 && u->entry_len<BW_WALLET_PIN_MAX) {
                u->entry[u->entry_len++]=(char)('1'+row*3u+col);
                u->entry[u->entry_len]=0;u->dirty=true;
            }
        } else if(y>=346 && y<398) {
            if(x<106 && u->entry_len<BW_WALLET_PIN_MAX) {
                u->entry[u->entry_len++]='0';u->entry[u->entry_len]=0;
            } else if(x>=212 && u->entry_len)u->entry[--u->entry_len]=0;
            u->dirty=true;
        } else if(y>=410 && y<459)accept_pin(u,now);
        return;
    }
    if(!ui_ready(s))return;
    if(u->page==BW_HDUI_HOME) {
        enum home_action action=home_action_at(x,y);
        if(action==HOME_NEW){
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
            if(bw_storage_status()==BW_STORAGE_READY){page(u,BW_HDUI_VAULT_REPLACE_INFO);return;}
#endif
            page(u,BW_HDUI_SOURCE);return;}
        if(action==HOME_RECOVERY){
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
            if(bw_storage_status()==BW_STORAGE_READY){page(u,BW_HDUI_VAULT_REPLACE_INFO);return;}
#endif
            u->last_result=bw_session_local_recovery_begin(s,now);
            page(u,u->last_result==BW_SESSION_NEEDS_DELETE?BW_HDUI_REPLACE:BW_HDUI_RECOVERY);return;}
        if(action==HOME_ADDRESSES){if(s->backup_checked)page(u,BW_HDUI_ADDRESS);return;}
        if(action==HOME_EXPORT){if(s->backup_checked)page(u,BW_HDUI_EXPORT_CONFIRM);return;}
        if(action==HOME_SIGN){page(u,BW_HDUI_SIGNING);
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
            bw_session_local_activity(s,now);
#endif
            return;}
        if(action==HOME_MORE){page(u,BW_HDUI_MORE);return;}
        if(action==HOME_LOCK){u->recognition_acknowledged=false;
            bw_wallet_lock(c);page(u,BW_HDUI_PIN);return;}
    } else if(u->page==BW_HDUI_MORE) {
        if(x>=220u && x<308u && y>=74u && y<112u) {
            u->language_return=BW_HDUI_MORE;page(u,BW_HDUI_LANGUAGE);return;
        }
        unsigned action=tile_at(more_tiles,MORE_ACTION_COUNT,x,y);
        if(action==MORE_NAME){if(s->has_wallet)page(u,BW_HDUI_NAME);return;}
        if(action==MORE_RECOGNITION){if(s->has_wallet)page(u,BW_HDUI_RECOGNITION);return;}
        if(action==MORE_DELETE){if(s->has_wallet)page(u,BW_HDUI_DELETE_CONFIRM);return;}
        if(action==MORE_FIRMWARE){u->last_result=bw_session_local_firmware_check(s,now);
            page(u,BW_HDUI_FIRMWARE);return;}
        if(action==MORE_DIAGNOSTICS){page(u,BW_HDUI_DIAGNOSTICS);return;}
        if(action==MORE_DONATION){page(u,BW_HDUI_DONATION);return;}
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(s->bip39_passphrase_required && s->public_only && bw_storage_status()==BW_STORAGE_READY &&
           action==MORE_PHRASE){page(u,BW_HDUI_PHRASE_STORAGE);return;}
#endif
        if(x>=16 && x<304 && y>=394 && y<444){page(u,BW_HDUI_HOME);return;}
    } else if(u->page==BW_HDUI_DONATION) {
        if(x>=16 && x<304 && y>=394 && y<444){page(u,BW_HDUI_MORE);return;}
        if(y>=363u && y<390u) {
            if(x>=16u && x<100u && u->donation_index>0u)u->donation_index--;
            else if(x>=220u && x<304u && u->donation_index+1u<BW_DONATION_ADDRESS_COUNT)
                u->donation_index++;
            u->dirty=true;return;
        }
    } else if(u->page==BW_HDUI_DIAGNOSTICS) {
        if(x>=16 && x<156 && y>=398 && y<446) {
            page(u,BW_HDUI_MORE);return;
        }
        if(x>=164 && x<304 && y>=398 && y<446 &&
           u->diagnostics.state!=BW_DIAG_RUNNING && u->diagnostics.state!=BW_DIAG_FAIL) {
            bw_session_local_activity(s,now);
            u->diagnostics_request=true;u->diagnostics_presented=false;
            u->require_release=true;u->release_polls=0;u->dirty=true;return;
        }
    } else if(u->page==BW_HDUI_RECOGNITION_SHOW) {
        if(x>=16 && x<304 && y>=395 && y<443){
            u->recognition_acknowledged=true;page(u,BW_HDUI_HOME);
        }
    } else if(u->page==BW_HDUI_SIGNING) {
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(x>=16 && x<304 && y>=398 && y<446) {
            if(u->sign_phase==BW_HD_SIGN_REVIEW) {
                unsigned last=(unsigned)u->sign_review.output_count+1u;
                if(x>=110 && x<210) {page(u,BW_HDUI_HOME);return;}
                if(x>=16 && x<102 && u->sign_page>0) {
                    u->sign_page--;bw_session_local_activity(s,now);
                } else if(x>=218 && x<304 && u->sign_page<last) {
                    u->sign_page++;bw_session_local_activity(s,now);
                } else if(x>=218 && x<304 && u->sign_page==last) {
                    uint16_t all=(uint16_t)((1u<<(last+1u))-1u);
                    if((u->sign_seen&all)==all) {
                        u->sign_request=true;
                    }
                }
                u->require_release=true;u->release_polls=0;u->dirty=true;
                return;
            }
            page(u,BW_HDUI_HOME);return;
        }
#else
        if(x>=16 && x<304 && y>=395 && y<443)page(u,BW_HDUI_HOME);
#endif
    } else if(u->page==BW_HDUI_DELETE_CONFIRM) {
        if(management_read_only(s)) {
            if(y>=395 && y<443)page(u,BW_HDUI_MORE);
            return;
        }
        if(x>=16 && x<304 && y>=330 && y<384) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
            if(bw_storage_status()==BW_STORAGE_READY) {
                u->manage_action=BW_STORAGE_MANAGE_DELETE;
                u->manage_started_ms=now;u->manage_seen_ms=now;
                page(u,BW_HDUI_MANAGE_PASSWORD);
                return;
            }
#endif
            u->last_result=bw_session_local_delete_wallet(s,now);
            if(u->last_result==BW_SESSION_OK)page(u,BW_HDUI_HOME);
            else u->dirty=true;
        } else if(x>=16 && x<304 && y>=395 && y<443)page(u,BW_HDUI_MORE);
    } else if(u->page==BW_HDUI_NAME || u->page==BW_HDUI_RECOGNITION) {
        if(management_read_only(s)) {
            if(y>=395 && y<443)page(u,BW_HDUI_MORE);
            return;
        }
        name_key(u,x,y,now);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    } else if(u->page==BW_HDUI_VAULT_REPLACE_INFO) {
        if(x>=16 && x<304 && y>=395 && y<443)page(u,BW_HDUI_HOME);
#endif
    } else if(u->page==BW_HDUI_SOURCE) {
        unsigned action=tile_at(source_tiles,3u,x,y);
        if(action==0u)u->source=BW_SESSION_SOURCE_HW;
        else if(action==1u)u->source=BW_SESSION_SOURCE_DICE;
        else if(action==2u)u->source=BW_SESSION_SOURCE_DICE_MIX;
        else if(x>=16 && x<304 && y>=384 && y<432){page(u,BW_HDUI_HOME);return;}
        else return;
        u->last_result=bw_session_local_new(s,u->source,now);
        if(u->last_result==BW_SESSION_NEEDS_DELETE)page(u,BW_HDUI_REPLACE);
        else if(u->last_result==BW_SESSION_OK) {
            u->word_page=0;
            page(u,s->phase==BW_SESSION_DICE?BW_HDUI_DICE:BW_HDUI_WORDS);
        }
        else u->dirty=true;
    } else if(u->page==BW_HDUI_REPLACE) {
        if(y>=330 && y<378){u->last_result=bw_session_local_replace_confirm(s,now);
            if(u->last_result==BW_SESSION_OK)page(u,s->phase==BW_SESSION_DICE?
                BW_HDUI_DICE:s->phase==BW_SESSION_RECOVERY?BW_HDUI_RECOVERY:BW_HDUI_WORDS);}
        else if(y>=390){bw_session_cancel(s);page(u,BW_HDUI_HOME);}
    } else if(u->page==BW_HDUI_DICE) {
        if(y>=170 && y<330){unsigned row=(y-170u)/80u,col=x/106u;
            if(col<3)u->last_result=bw_session_local_dice_add(s,(uint8_t)(1+row*3+col),now);
            u->dirty=true;}
        else if(y>=340 && y<390){u->last_result=bw_session_local_dice_finish(s,now);
            if(u->last_result==BW_SESSION_OK){u->word_page=0;page(u,BW_HDUI_WORDS);}else u->dirty=true;}
        else if(y>=400){bw_session_cancel(s);page(u,BW_HDUI_HOME);}
    } else if(u->page==BW_HDUI_WORDS) {
        if(y>=398 && y<451){
            if(x<100 && u->word_page==0){bw_session_cancel(s);page(u,BW_HDUI_HOME);return;}
            if(x<100 && u->word_page>0){u->word_page--;u->dirty=true;}
            else if(x>214){
                if(u->word_page<5){u->word_page++;u->dirty=true;}
                else {u->last_result=bw_session_local_backup_begin(s,now);
                    if(u->last_result==BW_SESSION_OK)page(u,BW_HDUI_CHALLENGE);}
            }
            bw_session_local_activity(s,now);
        }
    } else if(u->page==BW_HDUI_CHALLENGE || u->page==BW_HDUI_RECOVERY) {
        if(y>=438){bw_session_cancel(s);page(u,BW_HDUI_HOME);return;}
        keyboard(u,x,y,now);
    } else if(u->page==BW_HDUI_ADDRESS) {
        if(y>=385){
            if(x<80)u->selected_branch^=1u;
            else if(x<160){if(u->address_index)u->address_index--;}
            else if(x<240){if(u->address_index<BWT_HD_MAX_INDEX)u->address_index++;}
            else if(x>=240){page(u,BW_HDUI_HOME);return;}
            bw_session_local_activity(s,now);u->dirty=true;
        }
    } else if(u->page==BW_HDUI_EXPORT_CONFIRM) {
        if(y>=330 && y<385){
            if(x<16 || x>=304)return;
#if defined(BWT_SD_PUBLIC_EXPORT)
            if(!u->export_presented || (x>=155 && x<165))return;
            u->export_sd=x>=165;
#endif
            bw_session_local_activity(s,now);
#if defined(BWT_NS_USB) && BWT_NS_USB
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
            if(
#if defined(BWT_SD_PUBLIC_EXPORT)
                !u->export_sd &&
#endif
                u->export_status!=6u) {u->last_result=BW_SESSION_DENIED;u->dirty=true;return;}
#endif
            u->last_result=bw_session_local_export_confirm(s,now);
            if(u->last_result!=BW_SESSION_OK){u->dirty=true;return;}
            u->export_status=1;
#endif
            u->export_page=0;page(u,BW_HDUI_EXPORT);}
        else if(x>=16 && x<304 && y>=395 && y<443){bw_session_cancel(s);page(u,BW_HDUI_HOME);}
    } else if(u->page==BW_HDUI_EXPORT) {
        if(y>=398){if(x<100 && u->export_page)u->export_page--;
            else if(x>214 && u->export_page<BW_HDUI_EXPORT_LAST_PAGE
#if defined(BWT_SD_PUBLIC_EXPORT)
                && (!u->export_sd || u->export_page<3u)
#endif
            )u->export_page++;
            else if(x>=100 && x<=214){bw_session_cancel(s);page(u,BW_HDUI_HOME);return;}
            bw_session_local_activity(s,now);u->dirty=true;}
    } else if(u->page==BW_HDUI_UPDATE) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(x>=16 && x<304 && y>=398 && y<446){page(u,BW_HDUI_FIRMWARE);return;}
        if(x>=16 && x<304 && y>=324 && y<376 && u->update_route==BW_UPDATE_AB &&
           u->update_presented && (uint32_t)(now-u->update_opened_ms)<30000u &&
           ui_ready(s) && s->public_only && s->backup_checked &&
           s->phase==BW_SESSION_WALLET_READY && bw_storage_status()==BW_STORAGE_READY) {
            u->update_request=true;u->update_presented=false;
        }
#endif
    } else if(u->page==BW_HDUI_FIRMWARE) {
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(!u->firmware_page && x>=16 && x<304 && y>=348 && y<386 &&
           u->update_route!=BW_UPDATE_UNKNOWN) {
            page(u,BW_HDUI_UPDATE);u->update_opened_ms=now;return;
        }
        if(y>=398 && y<446) {
            if(x<160){u->firmware_page^=1u;u->dirty=true;}
            else page(u,BW_HDUI_HOME);
            return;
        }
        if(u->firmware_page)return;
#endif
#if defined(BWT_NS_USB) && BWT_NS_USB && !BWT_BOOT_POLICY_PRODUCTION
        if(y>=348 && y<386 && !s->has_wallet) {
            u->security_test_request=x<160?1u:2u;
            return;
        }
#endif
        if(y>=398)page(u,BW_HDUI_HOME);
    }
    n=0;(void)n;
}
void bw_wallet_hd_ui_tick(bw_wallet_hd_ui *u,uint32_t now,bool boundary_ok,
        bool contact,uint16_t x,uint16_t y) {
    bw_wallet_state st; bool rising;
    if(!u || !u->session || !u->session->core)return;
    bw_session_tick(u->session,now,boundary_ok);
    st=u->session->core->state;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    bw_storage_state storage=bw_storage_status();
    uint32_t wait_ms=bw_storage_auth_wait_ms(now);
    if(st!=BW_WALLET_BLOCKED && storage!=BW_STORAGE_ERROR && wait_ms) {
        if(u->page!=BW_HDUI_AUTH_WAIT) {
            bw_wallet_hd_ui_wipe(u);page(u,BW_HDUI_AUTH_WAIT);
        }
        unsigned minutes=wait_ms==UINT32_MAX?0u:1u+(wait_ms-1u)/60000u;
        if(minutes!=u->wait_minutes){u->wait_minutes=minutes;u->dirty=true;}
        u->touch_down=contact;return;
    }
    if(u->page==BW_HDUI_AUTH_WAIT){u->wait_minutes=0;page(u,core_page(u));}
    if(u->page==BW_HDUI_UPDATE && u->update_route==BW_UPDATE_AB &&
       (uint32_t)(now-u->update_opened_ms)>=30000u)page(u,BW_HDUI_FIRMWARE);
    if(u->page==BW_HDUI_MANAGE_PHRASE || u->page==BW_HDUI_MANAGE_PASSWORD || u->page==BW_HDUI_MANAGE_BUSY) {
        u->manage_seen_ms=now;
        if((uint32_t)(now-u->manage_started_ms)>=90000u) {
            bw_storage_manage_cancel();page(u,core_page(u));
        }
    }
    if(storage!=u->observed_storage) {
        u->observed_storage=storage;
        if(storage==BW_STORAGE_MANAGING && u->page==BW_HDUI_MANAGE_BUSY) {
            u->dirty=true;
        } else if(u->page==BW_HDUI_MANAGE_BUSY &&
           (storage==BW_STORAGE_READY || storage==BW_STORAGE_EMPTY) &&
           !bw_storage_manage_active()) {
            bw_vault_result result=bw_storage_manage_result();
            if(result==BW_VAULT_OK || result==BW_VAULT_DELETED) {
                if(u->manage_action==BW_STORAGE_MANAGE_RECOGNITION)
                    u->recognition_acknowledged=true;
                page(u,storage==BW_STORAGE_EMPTY?core_page(u):BW_HDUI_MORE);
            } else page(u,BW_HDUI_MANAGE_RESULT);
        } else {bw_wallet_hd_ui_wipe(u);page(u,core_page(u));}
    }
    if(storage==BW_STORAGE_BUSY) {
        unsigned progress=bw_storage_progress();
        if(progress!=u->observed_progress){u->observed_progress=progress;u->dirty=true;}
    }
#endif
    if(st!=u->observed_core){
        if(st!=BW_WALLET_READY)u->recognition_acknowledged=false;
        u->observed_core=st; bw_wallet_hd_ui_wipe(u); page(u,core_page(u));
    }
    if(st==BW_WALLET_BLOCKED){page(u,core_page(u));u->touch_down=contact;return;}
    if(u->page==BW_HDUI_BOOT){
        u->touch_down=contact;
        uint32_t elapsed=(uint32_t)(now-u->started_ms);
        if(elapsed>=7000u){u->language_return=BW_HDUI_BOOT;page(u,BW_HDUI_LANGUAGE);}
        else if(elapsed>=4000u)page(u,BW_HDUI_IDENTITY);
        return;
    }
    if(u->page==BW_HDUI_IDENTITY){
        u->touch_down=contact;
        if((uint32_t)(now-u->started_ms)>=7000u){
            u->language_return=BW_HDUI_BOOT;page(u,BW_HDUI_LANGUAGE);
        }
        else {
            uint32_t portrait_ms=(uint32_t)(now-u->started_ms)-4000u;
            /* The last 600 ms show a still portrait. Missed intervals jump
             * to current wall time instead of queuing stale frames. */
            uint8_t frame=(uint8_t)((portrait_ms<2400u?portrait_ms:2400u)/40u);
            if(frame!=u->identity_frame){u->identity_frame=frame;u->dirty=true;}
        }
        return;
    }
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(st!=BW_WALLET_READY && u->page!=BW_HDUI_LANGUAGE &&
       u->page!=core_page(u))page(u,core_page(u));
    if(storage==BW_STORAGE_EMPTY && st==BW_WALLET_READY &&
       u->page==BW_HDUI_HOME && u->session->has_wallet &&
       u->session->backup_checked)page(u,core_page(u));
#else
    if(st!=BW_WALLET_READY && u->page!=BW_HDUI_PIN &&
       u->page!=BW_HDUI_LANGUAGE)page(u,BW_HDUI_PIN);
#endif
    if(u->require_release){
        u->touch_down=contact;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(manage_gate_page(u) && !u->manage_presented)return;
        if(u->page==BW_HDUI_UPDATE && !u->update_presented)return;
#endif
        if(!contact && ++u->release_polls>=5){u->require_release=false;u->release_polls=0;}
        if(contact)u->release_polls=0;
        return;
    }
    rising=contact && !u->touch_down;u->touch_down=contact;
    if(rising && x<320 && y<480)action(u,now,x,y);
}
static void wrap(const bw_wallet_canvas *c,int x,int y,const char *s,
        unsigned width,unsigned maxlines) {
    char line[81];unsigned glyphs=0,bytes=0,l=0;
    while(*s && l<maxlines) {
        unsigned n;
        (void)bw_font_next(s,&n);
        if(glyphs>=width){line[bytes]=0;small(c,x,y+(int)l*19,line,C_WHITE);
            glyphs=0;bytes=0;l++;if(l>=maxlines)break;}
        if(bytes+n>=sizeof line)break;
        memcpy(line+bytes,s,n);bytes+=n;s+=n;glyphs++;
    }
    if(bytes && l<maxlines){line[bytes]=0;small(c,x,y+(int)l*19,line,C_WHITE);}
}
/* Four address groups per line: all 75 permitted chars fit in five lines.
 * Spaces are presentation separators only; the verified address is untouched. */
static void address_large(const bw_wallet_canvas *c,const char *address,int y) {
    char line[20];unsigned column=0,row=0,group=0;
    while(*address && row<5u) {
        if(group==16u) {
            line[column]=0;put(c,17,y+(int)row*19,line,C_WHITE);
            column=0;group=0;row++;
            if(row==5u)break;
        }
        if(group && group%4u==0u)line[column++]=' ';
        line[column++]=*address++;group++;
    }
    if(column && row<5u){line[column]=0;put(c,17,y+(int)row*19,line,C_WHITE);}
}
/* Receive UI: Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0
 * The QR and text are drawn only after the same public address passes encoding. */
static bool receive_address_qr(const bw_wallet_canvas *c,const char *address) {
    uint8_t qr[BW_ADDRESS_QR_BYTES];
    if(!bw_address_qr_encode(address,qr))return false;
    /* Version 3: 29 modules, five pixels each, four white modules per side. */
    box(c,67,157,185,185,C_WHITE);
    for(int y=0;y<29;++y)for(int x=0;x<29;++x)
        if(qrcodegen_getModule(qr,x,y))box(c,87+x*5,177+y*5,5,5,C_BG);
    for(unsigned row=0;row<3u;++row) {
        char line[15];
        memcpy(line,address+row*14u,14u);line[14]=0;
        small(c,67,344+(int)row*13,line,C_WHITE);
    }
    memset(qr,0,sizeof qr);
    return true;
}
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
static void sign_draw(const bw_wallet_hd_ui *u,const bw_wallet_canvas *c) {
    char amount[32],index[12];
    const bwt_psbt_review *r=&u->sign_review;
    content_panel(c,110,275);
    if(u->sign_phase==BW_HD_SIGN_WAIT_UPLOAD) {
        heading(c,85,bwt_ui_text("TRANSAKTION LADEN","LOAD TRANSACTION"),C_WHITE);
        wrap(c,17,156,bwt_ui_text("PSBT VOM PC SENDEN. DANACH ADRESSEN UND BETRÄGE HIER PRÜFEN.",
            "SEND PSBT FROM YOUR PC. THEN CHECK ADDRESSES AND AMOUNTS HERE."),35,3);
        small(c,17,290,bwt_ui_text("NOCH KEINE SIGNATUR","NOT SIGNED YET"),C_DIM);
    } else if(u->sign_phase==BW_HD_SIGN_REVIEW &&
              u->sign_page>0 && u->sign_page<=r->output_count) {
        const bwt_psbt_output_review *o=&r->outputs[u->sign_page-1u];
        heading(c,81,o->kind==BWT_PSBT_CHANGE?bwt_ui_text("ZURÜCK AN DICH","BACK TO YOU"):
            o->kind==BWT_PSBT_OWN_RECEIVE?bwt_ui_text("EIGENEN EMPFANG PRÜFEN","CHECK OWN RECEIPT"):
            bwt_ui_text("EMPFÄNGER PRÜFEN","CHECK RECIPIENT"),C_WHITE);
        snprintf(index,sizeof index,"%u / %u",(unsigned)u->sign_page,(unsigned)r->output_count);
        small(c,17,119,bwt_ui_text("AUSGANG","OUTPUT"),C_DIM);small(c,97,119,index,C_GOLD);
        small(c,17,145,o->kind==BWT_PSBT_CHANGE?bwt_ui_text("ZURÜCK AN EIGENE WALLET","BACK TO YOUR WALLET"):
            o->kind==BWT_PSBT_OWN_RECEIVE?bwt_ui_text("AN EIGENE EMPFANGSADRESSE","TO YOUR RECEIVE ADDRESS"):
            bwt_ui_text("EMPFÄNGER ERHÄLT (NETTO)","RECIPIENT RECEIVES (NET)"),C_WHITE);
        /* Full-width amount lines fit even the 21-million-BTC limit. The
         * output value is already the recipient's net amount: never subtract
         * the transaction fee a second time from any individual output. */
        sat_text(amount,o->value_sat);small(c,17,169,amount,C_GOLD);
        btc_text(amount,o->value_sat);small(c,17,188,amount,C_GOLD);
        small(c,17,219,bwt_ui_text("VOLLSTÄNDIGE ADRESSE","FULL ADDRESS"),C_DIM);
        address_large(c,o->address,237);
        if(o->kind!=BWT_PSBT_RECIPIENT) {
            number(index,o->index);
            small(c,17,333,o->branch?bwt_ui_text("EIGENER PFAD: /1/","OWN PATH: /1/"):
                bwt_ui_text("EIGENER PFAD: /0/","OWN PATH: /0/"),C_DIM);
            small(c,161,333,index,C_DIM);
        }
        small(c,17,357,bwt_ui_text("GEBÜHR SEPARAT IN DER ÜBERSICHT","FEE SHOWN SEPARATELY IN SUMMARY"),C_DIM);
    } else if(u->sign_phase==BW_HD_SIGN_REVIEW &&
              u->sign_page==0u) {
        heading(c,80,bwt_ui_text("BITCOIN SENDEN","SEND BITCOIN"),C_WHITE);
        unsigned recipients=0;
        const bwt_psbt_output_review *recipient=NULL;
        for(unsigned i=0;i<r->output_count;++i) {
            if(r->outputs[i].kind!=BWT_PSBT_CHANGE) {
                recipient=&r->outputs[i];
                ++recipients;
            }
        }
        /* Display only payment outputs and the fee of this reviewed PSBT.
         * The receiver gets the full output amount. No balance is requested. */
        const char *labels[]={recipients>1u?
            bwt_ui_text("EMPFÄNGER ERHALTEN ZUSAMMEN","RECIPIENTS RECEIVE IN TOTAL"):
            recipients?bwt_ui_text("BEIM EMPFÄNGER KOMMT AN","RECIPIENT RECEIVES"):
                bwt_ui_text("ZAHLUNGSBETRAG","PAYMENT AMOUNT"),
            bwt_ui_text("NETZWERKGEBÜHR","NETWORK FEE")};
        const uint64_t values[]={r->recipient_sat,r->fee_sat};
        for(unsigned i=0;i<2u;++i) {
            int y=123+(int)i*78;
            small(c,17,y,labels[i],C_DIM);
            sat_text(amount,values[i]);
            if(strlen(amount)*BW_FONT_LARGE_ADVANCE<=286u)put(c,17,y+18,amount,C_WHITE);
            else small(c,17,y+18,amount,C_WHITE);
            btc_text(amount,values[i]);small(c,17,y+42,amount,C_GOLD);
        }
        if(recipients==1u) {
            small(c,17,273,bwt_ui_text("EMPFÄNGERADRESSE","RECIPIENT ADDRESS"),C_DIM);
            address_large(c,recipient->address,292);
        } else if(recipients) {
            number(index,recipients);
            small(c,17,280,bwt_ui_text("ZAHLUNGSAUSGÄNGE","PAYMENT OUTPUTS"),C_DIM);
            put(c,17,301,index,C_WHITE);
            small(c,17,351,bwt_ui_text("ADRESSEN UND EINZELBETRÄGE FOLGEN",
                "ADDRESSES AND AMOUNTS FOLLOW"),C_DIM);
        } else {
            small(c,17,295,bwt_ui_text("NUR RÜCKGABE AN EIGENE ADRESSE",
                "ONLY CHANGE TO YOUR OWN ADDRESS"),C_DIM);
        }
    } else if(u->sign_phase==BW_HD_SIGN_REVIEW) {
        heading(c,82,bwt_ui_text("JETZT SIGNIEREN?","SIGN NOW?"),C_RED);
        small(c,17,132,bwt_ui_text("ADRESSEN UND NETTOBETRÄGE","CHECK ADDRESSES AND NET AMOUNTS"),C_WHITE);
        small(c,17,151,bwt_ui_text("ALLER EMPFÄNGER PRÜFEN.","OF ALL RECIPIENTS."),C_WHITE);
        small(c,17,180,bwt_ui_text("DAS GERÄT SIGNIERT GENAU","THIS DEVICE SIGNS THIS"),C_WHITE);
        small(c,17,199,bwt_ui_text("DIESE TRANSAKTION.","EXACT TRANSACTION."),C_WHITE);
        small(c,17,228,bwt_ui_text("BLOCKCHAIN-STATUS DER EINGÄNGE","BLOCKCHAIN STATUS OF INPUTS"),C_DIM);
        small(c,17,247,bwt_ui_text("IST NICHT BESTÄTIGT.","HAS NOT BEEN CONFIRMED."),C_DIM);
        small(c,17,271,bwt_ui_text("NETZWERKGEBÜHR (SEPARAT)","NETWORK FEE (SEPARATE)"),C_DIM);
        sat_text(amount,r->fee_sat);small(c,17,291,amount,C_GOLD);
        btc_text(amount,r->fee_sat);small(c,17,311,amount,C_GOLD);
        small(c,17,340,r->replaceable?bwt_ui_text("RBF: JA","RBF: YES"):bwt_ui_text("RBF: NEIN","RBF: NO"),C_WHITE);
        number(index,r->locktime);small(c,125,340,"LOCKTIME",C_DIM);
        small(c,215,340,index,C_WHITE);
        number(index,r->fee_rate_upper_sat_vbyte);
        small(c,17,365,bwt_ui_text("RATE MAX. SAT/VB","MAX. RATE SAT/VB"),C_DIM);
        small(c,205,365,index,C_WHITE);
    } else if(u->sign_phase==BW_HD_SIGN_BUSY) {
        heading(c,85,bwt_ui_text("FREIGABE ERTEILT","APPROVAL RECEIVED"),C_WHITE);
        wrap(c,17,158,bwt_ui_text("BITTE WARTEN. DIE LOKALE SIGNATUR BEGINNT NACH DIESER ANZEIGE.",
            "PLEASE WAIT. LOCAL SIGNING BEGINS AFTER THIS SCREEN."),35,4);
    } else if(u->sign_phase==BW_HD_SIGN_RESULT) {
        heading(c,85,bwt_ui_text("ERGEBNIS BEREIT","RESULT READY"),C_GREEN);
        wrap(c,17,158,bwt_ui_text("DER PC LIEST DIE SIGNIERTE PSBT. KEIN BROADCAST DURCH DIESES GERÄT.",
            "THE PC READS THE SIGNED PSBT. THIS DEVICE DOES NOT BROADCAST IT."),35,4);
    } else if(u->sign_phase==BW_HD_SIGN_DONE) {
        heading(c,85,bwt_ui_text("ÜBERTRAGUNG FERTIG","TRANSFER COMPLETE"),C_GREEN);
        small(c,17,163,bwt_ui_text("PC-DATEI SEPARAT PRÜFEN","CHECK THE PC FILE SEPARATELY"),C_DIM);
    } else {
        heading(c,85,bwt_ui_text("SIGNIEREN: FEHLER","SIGNING ERROR"),C_RED);
        small(c,17,163,bwt_ui_text("VORGANG ABGEBROCHEN","PROCESS CANCELLED"),C_WHITE);
    }
    if(u->sign_phase==BW_HD_SIGN_REVIEW) {
        button(c,16,398,86,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
        button(c,110,398,100,48,bwt_ui_text("ABBRUCH","CANCEL"),C_EDGE);
        unsigned last=(unsigned)r->output_count+1u;
        uint16_t all=(uint16_t)((1u<<(last+1u))-1u);
        button(c,218,398,86,48,u->sign_page==last?bwt_ui_text("SIGNIEREN","SIGN"):bwt_ui_text("WEITER","NEXT"),
            u->sign_page==last && (u->sign_seen&all)!=all?C_EDGE:C_BLUE);
    } else button(c,16,398,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
}
#endif
static bool ehr_measurement_complete(const bw_diagnostics_report *r) {
    return r->state==BW_DIAG_PASS &&
        r->completed_mask==((1u<<BW_DIAG_COUNT)-1u) && !r->failed_mask &&
        !r->failure_reason &&
        r->next_test==BW_DIAG_COUNT && r->elapsed_ms<BW_DIAGNOSTICS_MAX_DURATION_MS &&
        r->blocks==BW_ENTROPY_MEASUREMENT_BLOCKS && bw_entropy_metrics_valid(&r->metrics) &&
        r->metrics.blocks==BW_ENTROPY_MEASUREMENT_BLOCKS &&
          bw_entropy_window_plausible(&r->metrics);
}
static void draw_rng_status(const bw_wallet_canvas *c,uint16_t y,
                            const bw_diagnostics_report *r,bool complete) {
    const char *label;
    uint16_t color=C_DIM;
    if(complete){label=bwt_ui_text("RNG-LIVETEST BESTANDEN","RNG LIVE TEST PASSED");color=C_GREEN;}
    else if(r->state==BW_DIAG_FAIL || r->failed_mask){label=bwt_ui_text("RNG-LIVETEST FEHLER","RNG LIVE TEST FAILED");color=C_RED;}
    else if(r->state==BW_DIAG_CANCELLED){label=bwt_ui_text("RNG-LIVETEST ABGEBROCHEN","RNG LIVE TEST CANCELLED");color=C_GOLD;}
    else if(r->state==BW_DIAG_RUNNING){label=bwt_ui_text("RNG-LIVETEST LÄUFT","RNG LIVE TEST RUNNING");color=C_GOLD;}
    else if(r->state==BW_DIAG_PASS){label=bwt_ui_text("RNG-LIVETEST UNVOLLSTÄNDIG","RNG LIVE TEST INCOMPLETE");color=C_GOLD;}
    else label=bwt_ui_text("RNG-LIVETEST BEREIT","RNG LIVE TEST READY");
    small(c,17,y,label,color);
}
void bw_wallet_hd_ui_draw(bw_wallet_hd_ui *u,const bw_wallet_canvas *c,uint32_t now) {
    bw_wallet_session *s; bw_wallet_core *core; char num[12],word[20],addr[76],name[33];
    unsigned i; bw_fw_report fw; bwt_hd_public pub;
    if(!u || !u->session || !c)return;
    s=u->session;core=s->core;
    bw_session_tick(s,now,true);
    if(core->state==BW_WALLET_BLOCKED){bw_wallet_hd_ui_wipe(u);page(u,core_page(u));}
    else if(core->state!=BW_WALLET_READY && u->page!=BW_HDUI_BOOT &&
            u->page!=BW_HDUI_IDENTITY && u->page!=BW_HDUI_LANGUAGE){
        u->recognition_acknowledged=false;page(u,core_page(u));
    }
    if(c->clear)c->clear(c->ctx,C_BG);
    if(u->page==BW_HDUI_BOOT) {
        boot_logo(c);
        small(c,40,389,bwt_ui_text("Dein Bitcoin-Wallet BitNeryvo","Your Bitcoin wallet BitNeryvo"),C_WHITE);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        small(c,28,418,bwt_ui_text("DEV | MAINNET | VERSCHL. SPEICHER","DEV | MAINNET | ENCRYPTED VAULT"),C_DIM);
#else
        small(c,44,418,core->boot.dev_flash?
            "DEV | MAINNET | FLASH-DEMO":
            "DEV | MAINNET | RAM-DEMO",C_DIM);
#endif
        small(c,36,443,core->boot.secure_boot_enabled?
            bwt_ui_text("SECURE BOOT: AKTIV","SECURE BOOT: ON"):
            bwt_ui_text("SECURE BOOT: NICHT AKTIV","SECURE BOOT: OFF"),C_DIM);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        small(c,28,463,bwt_ui_text("TESTVAULT: PASSWORT ERFORDERLICH","TEST VAULT: PASSWORD REQUIRED"),C_DIM);
#else
        small(c,60,463,bwt_ui_text("WALLET WEG BEI NEUSTART","WALLET LOST ON RESTART"),C_DIM);
#endif
        u->dirty=false;return;
    }
    if(u->page==BW_HDUI_IDENTITY) {
        const char *brand="TEDDYSOLUTIONS";
        const char *security="SECURITY";
        const char *product="BITNERYVO";
        const char *tagline=bwt_ui_text("Dein Schlüssel. Deine Entscheidung.",
                                      "Your key. Your choice.");
        bw_visual_text(c,(320-bw_visual_width(brand,18))/2,18,brand,18,C_GOLD);
        bw_visual_text(c,(320-bw_visual_width(security,12))/2,46,security,12,C_DIM);
        box(c,135,68,50,2,C_GOLD);
        bw_visual_portrait(c,16,77,(uint32_t)(now-u->started_ms-4000u));
        bw_visual_text(c,(320-bw_visual_width(product,24))/2,379,product,24,C_WHITE);
        bw_visual_text(c,(320-bw_visual_width(tagline,12))/2,418,tagline,12,C_DIM);
#if defined(BWT_DIY_CHIPID_PRODUCTION) && BWT_DIY_CHIPID_PRODUCTION
        small(c,52,454,"DIY CHIP-ID / 1.2.3-RC4 DEV",C_DIM);
#else
        small(c,111,454,"MAINNET / DEV",C_DIM);
#endif
        u->dirty=false;return;
    }
    box(c,0,0,320,65,C_PANEL);
    bw_visual_emblem(c,16,18);
    bw_visual_text(c,52,13,"BITNERYVO",24,C_GOLD);
#if defined(BWT_DIY_RAM_TEST) && BWT_DIY_RAM_TEST
    small(c,52,44,"DIY / RAM-TEST / 1.2.3-RC3",C_DIM);
#elif defined(BWT_DIY_CHIPID_PRODUCTION) && BWT_DIY_CHIPID_PRODUCTION
    small(c,52,44,"DIY / FW 1.2.3-RC4 / USB",C_DIM);
#elif defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
#if defined(BWT_R5_AB) && BWT_R5_AB
    small(c,52,44,"MAINNET / FW 1.2.2 / A/B",C_DIM);
#else
    small(c,52,44,"MAINNET / FW 1.2.3-RC3 / USB",C_DIM);
#endif
#else
    small(c,52,44,"MAINNET / DEV / 0.4 TEST",C_DIM);
#endif
    box(c,14,65,292,1,C_EDGE);
    box(c,14,65,24,1,C_GOLD);
    if(u->last_result==BW_SESSION_FAILED)
        small(c,12,68,bwt_ui_text("PRÜFUNG FEHLER - ERNEUT PRÜFEN","CHECK FAILED - TRY AGAIN"),C_RED);
    else if(u->last_result==BW_SESSION_INPUT)
        small(c,12,68,bwt_ui_text("EINGABE UNGÜLTIG","INVALID INPUT"),C_RED);
    else if(u->last_result==BW_SESSION_INCOMPLETE)
        small(c,12,68,bwt_ui_text("EINGABE NOCH NICHT VOLLSTÄNDIG","INPUT INCOMPLETE"),C_GOLD);
    if(u->page==BW_HDUI_LANGUAGE) {
        heading(c,91,bwt_ui_text("SPRACHE WÄHLEN","CHOOSE LANGUAGE"),C_WHITE);
        small(c,17,132,bwt_ui_text("Für diesen Start","For this session"),C_DIM);
        button(c,16,170,288,60,"DEUTSCH",C_PANEL);
        button(c,16,258,288,60,"ENGLISH",C_PANEL);
        small(c,17,352,bwt_ui_text("Später: Mehr > DE/EN",
                                   "Later: More > DE/EN"),C_DIM);
    } else if(u->page==BW_HDUI_BLOCKED){content_panel(c,145,110);
        heading(c,109,bwt_ui_text("SICHERHEITSSTOPP","SECURITY STOP"),C_RED);
        small(c,17,154,bwt_ui_text("GRENZE FEHLERHAFT. NEUSTART.","BOUNDARY FAULT. RESTART."),C_WHITE);}
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    else if(u->page==BW_HDUI_AUTH_WAIT) {
        heading(c,91,bwt_ui_text("WALLET GESPERRT","WALLET LOCKED"),C_GOLD);
        content_panel(c,140,177);
        uint32_t remaining=bw_storage_auth_wait_ms(now);
        if(remaining==UINT32_MAX) {
            small(c,17,158,bwt_ui_text("SPERRSTATUS NICHT LESBAR","LOCK STATUS UNAVAILABLE"),C_WHITE);
        } else {
            small(c,17,158,bwt_ui_text("ANMELDESPERRE","LOGIN LOCKOUT"),C_WHITE);
            char line[32];
            (void)snprintf(line,sizeof line,bwt_ui_text("NOCH %lu MIN","%lu MIN LEFT"),(unsigned long)(remaining?1u+(remaining-1u)/60000u:0u));
            put(c,17,207,line,C_GOLD);
            small(c,17,266,bwt_ui_text("GERÄT EINGESCHALTET LASSEN.","KEEP DEVICE POWERED ON."),C_WHITE);
        }
    }
#endif
    else if(u->page==BW_HDUI_PIN){
        const char *title=core->state==BW_WALLET_PIN_NEW?bwt_ui_text("TEST-PIN ANLEGEN","SET TEST PIN"):
            core->state==BW_WALLET_PIN_CONFIRM?bwt_ui_text("PIN WIEDERHOLEN","REPEAT PIN"):
            core->state==BW_WALLET_LOCKED?bwt_ui_text("PIN EINGEBEN","ENTER PIN"):
            bwt_ui_text("BITTE WARTEN","PLEASE WAIT");
        content_panel(c,130,50);
        heading(c,91,title,C_WHITE);small(c,18,139,bwt_ui_text("6 BIS 12 ZIFFERN","6 TO 12 DIGITS"),C_DIM);
        for(i=0;i<u->entry_len;i++)box(c,20+(int)i*24,164,12,12,C_GOLD);
        for(i=0;i<3;i++){unsigned j;
            for(j=0;j<3;j++){number(num,1+i*3+j);
                button(c,5+(int)j*106,190+(int)i*52,100,45,num,C_PANEL);}}
        button(c,5,346,100,45,"0",C_PANEL);
        button(c,217,346,100,45,"DEL",C_PANEL);
        button(c,18,410,284,44,bwt_ui_text("WEITER","NEXT"),C_BLUE);
    } else if(u->page==BW_HDUI_HOME){
        if(s->has_wallet && bw_session_name(s,name,sizeof name) && name[0])
            bw_visual_text(c,17,80,name,
                bw_visual_width(name,24)<=286?24:15,C_WHITE);
        else bw_visual_text(c,17,80,bwt_ui_text("MEINE WALLET","MY WALLET"),24,C_WHITE);
        draw_home_tiles(c);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        small(c,16,459,s->has_wallet?
            bwt_ui_text("TESTVAULT | LOKAL","TEST VAULT | LOCAL"):
            bwt_ui_text("KEINE WALLET","NO WALLET"),C_DIM);
#else
        small(c,16,459,s->has_wallet?
            bwt_ui_text("WALLET WEG BEI NEUSTART","WALLET LOST ON RESTART"):
            bwt_ui_text("KEINE WALLET","NO WALLET"),C_DIM);
#endif
        bw_entropy_clear(name,sizeof name);
    } else if(u->page==BW_HDUI_MORE) {
        heading(c,87,bwt_ui_text("MEHR","MORE"),C_WHITE);
        button(c,220,76,88,34,"DE/EN",C_PANEL);
        bool phrase_available=false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        phrase_available=s->bip39_passphrase_required && s->public_only &&
            bw_storage_status()==BW_STORAGE_READY;
#endif
        draw_more_tiles(c,phrase_available);
        if(!s->has_wallet)small(c,17,459,bwt_ui_text("WALLET-FUNKTIONEN ERST NACH BACKUP","WALLET FEATURES AFTER BACKUP"),C_DIM);
    } else if(u->page==BW_HDUI_DONATION) {
        /* Text and QR consume the same fixed public address. Never truncate. */
        unsigned index=u->donation_index<BW_DONATION_ADDRESS_COUNT?u->donation_index:0u;
        const bw_donation_destination *destination=&bw_donation_destinations[index];
        const char *address=destination->address;
        char title[32];
        (void)snprintf(title,sizeof title,bwt_ui_text("SPENDE %u/3","DONATE %u/3"),index+1u);
        heading(c,72,title,C_WHITE);
        heading(c,96,"CRYSTALLWALLET UG",C_WHITE);
        if(strlen(address)==42u) {
            /* Four-module white quiet zone; five pixels per module. */
            box(c,67,123,185,185,C_WHITE);
            for(unsigned y=0;y<29u;++y)for(unsigned x=0;x<29u;++x) {
                unsigned bit=y*29u+x;
                if(destination->qr[bit/8u]&(0x80u>>(bit%8u)))
                    box(c,87+(int)x*5,143+(int)y*5,5,5,C_BG);
            }
            for(unsigned row=0;row<3u;++row) {
                char line[15];
                memcpy(line,address+row*14u,14u);line[14]=0;
                small(c,67,314+(int)row*17,line,C_WHITE);
            }
        } else small(c,17,180,bwt_ui_text("QR-FEHLER","QR ERROR"),C_RED);
        button(c,16,363,84,27,"<",C_PANEL);
        button(c,220,363,84,27,">",C_PANEL);
        small(c,126,370,"BITCOIN",C_GOLD);
        button(c,16,394,288,50,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
    } else if(u->page==BW_HDUI_DIAGNOSTICS) {
        const char *labels[]={"SHA-256 / SHA-512","HMAC","PBKDF2",
            "HMAC-DRBG",bwt_ui_text("BIP39 / 24 WÖRTER","BIP39 / 24 WORDS"),
            bwt_ui_text("KONDITIONIERUNG","CONDITIONING")};
        const bw_diagnostics_report *r=&u->diagnostics;
        bool metrics_ok=bw_entropy_metrics_valid(&r->metrics);
        const uint32_t kat_mask=(1u<<BW_DIAG_TRNG)-1u;
        bool kat_ok=(r->completed_mask&kat_mask)==kat_mask &&
            (r->failed_mask&kat_mask)==0u;
        bool measurement_full=ehr_measurement_complete(r);
        char line[52];
        heading(c,85,bwt_ui_text("ENTROPIE & KRYPTO","ENTROPY & CRYPTO"),C_WHITE);
        small(c,17,113,bwt_ui_text("EHR-MESSUNG | PRODUKTIONSMODUS","EHR MEASURE | PRODUCTION"),C_DIM);
        content_panel(c,137,139);
        for(i=0;i<6u;++i) {
            uint32_t bit=1u<<i;
            bool failed=(r->failed_mask&bit)!=0u;
            bool done=(r->completed_mask&bit)!=0u;
            bool running=r->state==BW_DIAG_RUNNING && r->next_test==i;
            const char *status=failed?bwt_ui_text("FEHLER","FAIL"):done?"OK":
                running?bwt_ui_text("LÄUFT","RUNNING"):bwt_ui_text("OFFEN","PENDING");
            int y=147+(int)i*21;
            small(c,17,y,labels[i],C_WHITE);
            small(c,302-(int)bw_font_glyph_count(status)*(int)BW_FONT_SMALL_ADVANCE,
                y,status,
                failed?C_RED:done?C_GREEN:running?C_GOLD:C_DIM);
        }
        if(r->state==BW_DIAG_IDLE) {
            small(c,17,287,bwt_ui_text("EHR-MESSUNG: NOCH NICHT GESTARTET","EHR: NOT STARTED"),C_DIM);
            small(c,17,306,bwt_ui_text("EINSEN: NOCH KEINE MESSUNG","ONES: NO MEASUREMENT"),C_DIM);
            small(c,17,325,bwt_ui_text("LÄNGSTE FOLGE: OFFEN","LONGEST RUN: PENDING"),C_DIM);
        } else if(metrics_ok) {
            (void)snprintf(line,sizeof line,bwt_ui_text("EHR-BLÖCKE: %lu / %u","EHR BLOCKS: %lu / %u"),
                (unsigned long)r->metrics.blocks,(unsigned)BW_ENTROPY_MEASUREMENT_BLOCKS);
            small(c,17,287,line,C_WHITE);
            uint32_t p;
            if(bw_entropy_metrics_ones_basis_points(&r->metrics,&p)) {
                (void)snprintf(line,sizeof line,bwt_ui_text("EINSEN: %lu,%02lu %% (%lu BITS)","ONES: %lu.%02lu %% (%lu BITS)"),
                    (unsigned long)(p/100u),(unsigned long)(p%100u),
                    (unsigned long)r->metrics.bits);
                small(c,17,306,line,C_WHITE);
            } else small(c,17,306,bwt_ui_text("EINSEN: NOCH KEINE MESSUNG","ONES: NO MEASUREMENT"),C_DIM);
            (void)snprintf(line,sizeof line,bwt_ui_text("LÄNGSTE FOLGE: %lu BITS","LONGEST RUN: %lu BITS"),
                (unsigned long)r->metrics.longest_run);
            small(c,17,325,line,C_WHITE);
        } else {
            small(c,17,287,bwt_ui_text("EHR-MESSWERTE: UNGÜLTIG","EHR METRICS: INVALID"),C_RED);
            small(c,17,306,bwt_ui_text("EINSEN: NICHT VERFÜGBAR","ONES: UNAVAILABLE"),C_DIM);
            small(c,17,325,bwt_ui_text("LÄNGSTE FOLGE: OFFEN","LONGEST RUN: PENDING"),C_DIM);
        }
        uint32_t millibits;
        if(measurement_full && bw_entropy_metrics_min_entropy_millibits(&r->metrics,&millibits)) {
            (void)snprintf(line,sizeof line,bwt_ui_text("H-MIN (BIT-HIST.): %lu,%03lu BIT/BIT","H-MIN: %lu.%03lu BIT/BIT"),
                (unsigned long)(millibits/1000u),(unsigned long)(millibits%1000u));
        } else {
            (void)snprintf(line,sizeof line,bwt_ui_text("DAUER: %lu,%01lu S","TIME: %lu.%01lu S"),
                (unsigned long)(r->elapsed_ms/1000u),
                (unsigned long)((r->elapsed_ms%1000u)/100u));
        }
        small(c,17,344,line,C_DIM);
        small(c,17,366,kat_ok?bwt_ui_text("FUNKTIONSTESTS OK","FUNCTION TESTS OK"):
            r->state==BW_DIAG_FAIL?bwt_ui_text("FUNKTIONSTESTS FEHLER","FUNCTION TESTS FAIL"):
            bwt_ui_text("FUNKTIONSTESTS OFFEN","FUNCTION TESTS PENDING"),kat_ok?C_GREEN:
            r->state==BW_DIAG_FAIL?C_RED:C_DIM);
        draw_rng_status(c,382,r,measurement_full);
        button(c,16,398,140,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
        button(c,164,398,140,48,r->state==BW_DIAG_RUNNING?bwt_ui_text("LÄUFT ...","RUNNING ..."):
            r->state==BW_DIAG_FAIL?bwt_ui_text("NEUSTART NÖTIG","RESTART NEEDED"):
            bwt_ui_text("TEST STARTEN","START TEST"),
            r->state==BW_DIAG_RUNNING || r->state==BW_DIAG_FAIL?C_EDGE:C_BLUE);
        small(c,17,459,bwt_ui_text("EHR = AUSGABE DES HARDWARE-RNG","EHR = HARDWARE RNG OUTPUT"),C_DIM);
    } else if(u->page==BW_HDUI_RECOGNITION_SHOW) {
        content_panel(c,145,169);
        heading(c,87,"ANTIPHISHING",C_WHITE);
        if(bw_session_recognition(s,name,sizeof name) && name[0])
            put(c,17,177,name,C_GOLD);
        else small(c,17,177,bwt_ui_text("NICHT GESETZT","NOT SET"),C_RED);
        small(c,17,253,bwt_ui_text("NUR WIEDERERKENNUNG","RECOGNITION ONLY"),C_DIM);
        small(c,17,278,bwt_ui_text("KEINE ECHTHEITSGARANTIE","NO AUTHENTICITY GUARANTEE"),C_RED);
        button(c,16,395,288,48,bwt_ui_text("WEITER","NEXT"),C_BLUE);
        bw_entropy_clear(name,sizeof name);
    } else if(u->page==BW_HDUI_SIGNING && !signing_keyboard(u)) {
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        sign_draw(u,c);
#else
        content_panel(c,130,222);
        heading(c,86,bwt_ui_text("SIGNIEREN","SIGN"),C_WHITE);
        small(c,17,149,bwt_ui_text("TRANSAKTIONSPRÜFUNG","TRANSACTION REVIEW"),C_WHITE);
        small(c,17,173,bwt_ui_text("NOCH NICHT VERFÜGBAR.","NOT YET AVAILABLE."),C_WHITE);
        small(c,17,197,bwt_ui_text("KEINE SIGNATUR MÖGLICH.","SIGNING UNAVAILABLE."),C_WHITE);
        small(c,17,290,bwt_ui_text("KEIN BLINDSIGNIEREN","NO BLIND SIGNING"),C_RED);
        button(c,16,395,288,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
#endif
    }
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    else if(u->page==BW_HDUI_PHRASE_STORAGE) {
        bool initial=bw_storage_status()==BW_STORAGE_EMPTY;
        bool saved=!initial && s->bip39_passphrase_stored;
        heading(c,85,"BIP39-PASSPHRASE",C_WHITE);
        content_panel(c,122,171);
        small(c,17,139,saved?bwt_ui_text("IM WALLET GESPEICHERT","STORED IN WALLET"):
              bwt_ui_text("MANUELLE EINGABE","MANUAL ENTRY"),C_GOLD);
        small(c,17,171,saved?bwt_ui_text("NACH DEM ENTFERNEN GIBST DU","AFTER REMOVAL YOU ENTER IT"):
              bwt_ui_text("BEIM SPEICHERN SCHÜTZT DEIN","WHEN SAVED, YOUR VAULT"),C_WHITE);
        small(c,17,194,saved?bwt_ui_text("SIE WIEDER SELBST EIN.","YOURSELF AGAIN."):
              bwt_ui_text("SPEICHERPASSWORT AUCH DIE","PASSWORD ALSO PROTECTS THE"),C_WHITE);
        if(!saved)small(c,17,217,"BIP39-PASSPHRASE.",C_WHITE);
        small(c,17,258,bwt_ui_text("SEPARATES BACKUP AUFBEWAHREN.","KEEP A SEPARATE BACKUP."),C_DIM);
        button(c,16,316,288,50,saved?bwt_ui_text("VOM GERÄT ENTFERNEN","REMOVE FROM DEVICE"):
               bwt_ui_text("VERSCHLÜSSELT SPEICHERN","SAVE ENCRYPTED"),C_PANEL);
        button(c,16,390,288,50,initial?bwt_ui_text("NUR EINGEBEN","ENTER ONLY"):
               bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
    }
    else if(u->page==BW_HDUI_MANAGE_BUSY) {
        content_panel(c,140,190);
        heading(c,94,bwt_ui_text("BITTE WARTEN","PLEASE WAIT"),C_WHITE);
        small(c,17,151,u->manage_action==BW_STORAGE_MANAGE_DELETE?
            bwt_ui_text("WALLET WIRD GELÖSCHT","DELETING WALLET"):
            bwt_ui_text("METADATEN WERDEN GEPRÜFT","CHECKING METADATA"),C_DIM);
        i=bw_storage_manage_progress();if(i>100u)i=100u;
        number(num,i);put(c,17,203,num,C_GOLD);small(c,65,210,"%",C_GOLD);
        small(c,17,286,bwt_ui_text("KEINE EINGABE MÖGLICH","INPUT DISABLED"),C_DIM);
    } else if(u->page==BW_HDUI_MANAGE_RESULT) {
        content_panel(c,135,170);
        heading(c,87,bwt_ui_text("NICHT BESTÄTIGT","NOT CONFIRMED"),C_RED);
        small(c,17,155,bw_storage_manage_result()==BW_VAULT_AUTH?
            bwt_ui_text("PASSWORT FALSCH","WRONG PASSWORD"):
            bwt_ui_text("KEINE ÄNDERUNG BESTÄTIGT","NO CHANGE CONFIRMED"),C_WHITE);
        small(c,17,184,bwt_ui_text("ERNEUT IM MENÜ BEGINNEN","RESTART FROM MENU"),C_DIM);
        button(c,16,395,288,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
    }
#endif
    else if(management_read_only(s) && (u->page==BW_HDUI_DELETE_CONFIRM ||
              u->page==BW_HDUI_NAME || u->page==BW_HDUI_RECOGNITION)) {
        content_panel(c,121,176);
        heading(c,84,u->page==BW_HDUI_DELETE_CONFIRM?bwt_ui_text("WALLET GESCHÜTZT","WALLET PROTECTED"):
            u->page==BW_HDUI_NAME?bwt_ui_text("WALLETNAME","WALLET NAME"):"ANTIPHISHING",C_WHITE);
        if(u->page!=BW_HDUI_DELETE_CONFIRM) {
            bool found=u->page==BW_HDUI_NAME?bw_session_name(s,name,sizeof name):
                bw_session_recognition(s,name,sizeof name);
            put(c,17,151,found && name[0]?name:bwt_ui_text("NICHT GESETZT","NOT SET"),C_GOLD);
            bw_entropy_clear(name,sizeof name);
        }
        small(c,17,234,bwt_ui_text("MENÜ MIT LESEZUGRIFF","READ ONLY MENU"),C_DIM);
        button(c,16,395,288,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
    } else if(u->page==BW_HDUI_DELETE_CONFIRM) {
        content_panel(c,138,169);
        heading(c,88,bwt_ui_text("WALLET LÖSCHEN?","DELETE WALLET?"),C_RED);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        wrap(c,17,147,bwt_ui_text("LOKALE GERÄTEWALLET WIRD GELÖSCHT. BLOCKCHAIN UND EXTERNE BACKUPS BLEIBEN. BACKUP VORHER PRÜFEN.",
                               "LOCAL WALLET WILL BE DELETED. BLOCKCHAIN AND EXTERNAL BACKUPS REMAIN. CHECK BACKUP FIRST."),37,5);
#else
        wrap(c,17,147,bwt_ui_text("DIESE TESTWALLET UND IHR NAME WERDEN GELÖSCHT. BACKUP VORHER PRÜFEN.",
                               "THIS TEST WALLET AND NAME WILL BE DELETED. CHECK BACKUP FIRST."),37,5);
#endif
        button(c,16,330,288,54,bwt_ui_text("WALLET JETZT LÖSCHEN","DELETE WALLET NOW"),C_RED);
        button(c,16,395,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_NAME || u->page==BW_HDUI_RECOGNITION) {
        content_panel(c,112,269);
        heading(c,80,u->page==BW_HDUI_NAME?bwt_ui_text("WALLETNAME","WALLET NAME"):"ANTIPHISHING",C_WHITE);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        small(c,17,116,bwt_ui_text("1-16 ZEICHEN | TESTVAULT","1-16 CHARS | TEST VAULT"),C_DIM);
#else
        small(c,17,116,bwt_ui_text("1-16 ZEICHEN | WEG BEI NEUSTART","1-16 CHARS | LOST ON RESTART"),C_DIM);
#endif
        put(c,17,135,u->name_entry,C_GOLD);
        for(i=0;i<48;i++) {
            char lower[2]={0,0}; const char *key=i==39u?"SP":name_keys[i];
            if(i<26u && u->name_lower){lower[0]=(char)('a'+i);key=lower;}
            button(c,3+(int)(i%8u)*40,159+(int)(i/8u)*36,36,32,key,C_PANEL);
        }
        button(c,4,387,96,46,"DEL",C_EDGE);
        button(c,118,387,198,46,bwt_ui_text("SPEICHERN","SAVE"),C_BLUE);
        button(c,12,441,296,35,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_PASSPHRASE_CHOICE) {
        heading(c,84,"BIP39-PASSPHRASE?",C_WHITE);
        content_panel(c,125,102);
        small(c,17,139,bwt_ui_text("NUR WENN DEIN BACKUP EINE","ONLY IF YOUR BACKUP USES"),C_WHITE);
        small(c,17,161,bwt_ui_text("ZUSATZPASSPHRASE VERWENDET.","AN EXTRA PASSPHRASE."),C_WHITE);
        small(c,17,197,bwt_ui_text("NICHT DAS SPEICHERPASSWORT.","NOT THE VAULT PASSWORD."),C_GOLD);
        button(c,16,246,288,50,bwt_ui_text("OHNE PASSPHRASE","NO PASSPHRASE"),C_PANEL);
        button(c,16,310,288,50,bwt_ui_text("MIT PASSPHRASE","WITH PASSPHRASE"),C_BLUE);
        small(c,17,378,bwt_ui_text("EINGABE NUR LOKAL AM GERÄT","ENTER ON DEVICE ONLY"),C_DIM);
        button(c,16,408,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(signing_keyboard(u) ||
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
              u->page==BW_HDUI_MANAGE_PASSWORD || u->page==BW_HDUI_MANAGE_PHRASE ||
#endif
              u->page==BW_HDUI_PASSPHRASE_ENTER ||
              u->page==BW_HDUI_PASSPHRASE_CONFIRM ||
              u->page==BW_HDUI_PASSPHRASE_UNLOCK) {
        bool sign_password=false;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        sign_password=signing_keyboard(u) && u->sign_phase==BW_HD_SIGN_PASSWORD;
#endif
        bool manage_password=false,manage_phrase=false;
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        manage_password=u->page==BW_HDUI_MANAGE_PASSWORD;
        manage_phrase=u->page==BW_HDUI_MANAGE_PHRASE;
#endif
        heading(c,79,sign_password || manage_password?bwt_ui_text("SPEICHERPASSWORT","VAULT PASSWORD"):
                u->page==BW_HDUI_PASSPHRASE_CONFIRM?bwt_ui_text("PASSPHRASE WIEDERHOLEN","REPEAT PASSPHRASE"):
                "BIP39-PASSPHRASE",C_WHITE);
        content_panel(c,108,275);
        small(c,17,112,manage_password?bwt_ui_text("NUR FÜR DIESE ÄNDERUNG","FOR THIS CHANGE ONLY"):
            signing_keyboard(u)?bwt_ui_text("NUR FÜR DIESE SIGNIERUNG","FOR THIS SIGNATURE ONLY"):
            bwt_ui_text("1-128 ASCII / KEINE UMLAUTE","1-128 ASCII / NO UMLAUTS"),C_DIM);
        number(num,u->vault_len);small(c,284,112,num,C_GOLD);
        secret_view_draw(u,c);
        small(c,17,153,u->phrase_overflow?bwt_ui_text("MAX 128: MIT DEL KORRIGIEREN","MAX 128: CORRECT WITH DEL"):
              u->vault_mismatch?bwt_ui_text("EINGABEN UNGLEICH / UNGÜLTIG","INPUTS DIFFER / INVALID"):
               secret_view_hint(u)?secret_view_hint(u):
              sign_password || manage_password?bwt_ui_text("20-128 ZEICHEN","20-128 CHARS"):
              manage_phrase?bwt_ui_text("MIT AKTUELLEM KONTO ABGLEICHEN","COMPARE WITH CURRENT ACCOUNT"):
              signing_keyboard(u)?bwt_ui_text("PASSWORT DER BIP39-WALLET","BIP39 WALLET PASSWORD"):
              bwt_ui_text("BIP39-PASSPHRASE EINGEBEN","ENTER BIP39 PASSPHRASE"),
              (u->vault_mismatch || u->phrase_overflow)?C_RED:C_DIM);
        unsigned total=u->phrase_symbols?34u:39u;
        for(i=0;i<total;++i) {
            char glyph[2]={phrase_character(u,i),0};const char *label=glyph;
            if(glyph[0]==' ')label="SP";
            if(!u->phrase_symbols && i==37u)label="Aa";
            if(!u->phrase_symbols && i==38u)label="!?";
            if(u->phrase_symbols && i==33u)label="ABC";
            button(c,3+(int)(i%8u)*40,168+(int)(i/8u)*34,36,30,label,C_PANEL);
        }
        button(c,4,389,96,42,"DEL",C_EDGE);
        button(c,118,389,198,42,manage_password?bwt_ui_text("BESTÄTIGEN","CONFIRM"):
               sign_password?bwt_ui_text("FREIGEBEN","APPROVE"):
               (signing_keyboard(u) || manage_phrase || u->page==BW_HDUI_PASSPHRASE_ENTER)?
               bwt_ui_text("WEITER","NEXT"):bwt_ui_text("ABLEITEN","DERIVE"),
               u->vault_len>=(sign_password || manage_password?20u:1u) && !u->phrase_overflow?C_BLUE:C_EDGE);
        button(c,12,441,296,35,u->page==BW_HDUI_PASSPHRASE_UNLOCK?
               bwt_ui_text("SPERREN","LOCK"):
               signing_keyboard(u) || manage_password || manage_phrase?bwt_ui_text("ABBRECHEN","CANCEL"):
               bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
    } else if(u->page==BW_HDUI_IMPORT_VERIFY) {
        heading(c,84,bwt_ui_text("WALLET ABGLEICHEN","VERIFY WALLET"),C_WHITE);
        content_panel(c,122,216);
        small(c,17,135,bwt_ui_text("ERSTE EMPFANGSADRESSE /0/0","FIRST RECEIVE ADDRESS /0/0"),C_GOLD);
        if(bw_session_address(s,0,0,addr,sizeof addr))address_large(c,addr,169);
        small(c,17,266,bwt_ui_text("MIT BISHERIGER WALLET VERGLEICHEN.","COMPARE WITH EXISTING WALLET."),C_WHITE);
        small(c,17,290,bwt_ui_text("JEDE PASSPHRASE ERGIBT EINE","EACH PASSPHRASE CREATES A"),C_DIM);
        small(c,17,312,bwt_ui_text("ANDERE GÜLTIGE WALLET.","DIFFERENT VALID WALLET."),C_DIM);
        button(c,16,358,288,50,bwt_ui_text("ADRESSE STIMMT","ADDRESS MATCHES"),C_BLUE);
        button(c,16,424,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    } else if(u->page==BW_HDUI_VAULT_OPEN || u->page==BW_HDUI_VAULT_CREATE ||
              u->page==BW_HDUI_VAULT_CONFIRM) {
        content_panel(c,108,275);
        heading(c,79,u->page==BW_HDUI_VAULT_OPEN?bwt_ui_text("SPEICHER ÖFFNEN","OPEN VAULT"):
            u->page==BW_HDUI_VAULT_CREATE?bwt_ui_text("SPEICHERPASSWORT","VAULT PASSWORD"):
            bwt_ui_text("PASSWORT WIEDERHOLEN","REPEAT PASSWORD"),C_WHITE);
        small(c,17,112,bwt_ui_text("20-128 ASCII ZEICHEN","20-128 ASCII CHARS"),C_DIM);
        number(num,u->vault_len);small(c,264,112,num,C_GOLD);
        secret_view_draw(u,c);
        if(u->page==BW_HDUI_VAULT_OPEN && bw_storage_last_error()==BW_VAULT_AUTH)
            small(c,17,153,bwt_ui_text("PASSWORT FALSCH - ERNEUT","WRONG PASSWORD - RETRY"),C_RED);
        else if(u->vault_mismatch)
            small(c,17,153,bwt_ui_text("EINGABEN UNGLEICH / UNGÜLTIG","INPUTS DIFFER / INVALID"),C_RED);
        else if(secret_view_hint(u))
            small(c,17,153,secret_view_hint(u),C_DIM);
        else if(u->page!=BW_HDUI_VAULT_OPEN)
            small(c,17,153,bwt_ui_text("SPERREN VERWIRFT DIE EINRICHTUNG","LOCKING CANCELS SETUP"),C_GOLD);
        else small(c,17,153,bwt_ui_text("SEPARAT VON BIP39/RECOVERY","SEPARATE FROM BIP39/RECOVERY"),C_DIM);
        for(i=0;i<41u;++i) {
            char lower[2]={0,0};const char *key=vault_keys[i];
            if(i<26u && u->vault_lower){lower[0]=(char)('a'+i);key=lower;}
            button(c,3+(int)(i%8u)*40,168+(int)(i/8u)*34,36,30,key,C_PANEL);
        }
        button(c,4,389,96,42,"DEL",C_EDGE);
        button(c,118,389,198,42,u->page==BW_HDUI_VAULT_CREATE?
               bwt_ui_text("WEITER","NEXT"):u->page==BW_HDUI_VAULT_OPEN?
               bwt_ui_text("ÖFFNEN","OPEN"):bwt_ui_text("SPEICHERN","SAVE"),C_BLUE);
        button(c,12,441,296,35,bwt_ui_text("EINGABE LÖSCHEN","CLEAR INPUT"),C_EDGE);
    } else if(u->page==BW_HDUI_VAULT_BUSY) {
        content_panel(c,140,190);
        heading(c,94,bwt_ui_text("BITTE WARTEN","PLEASE WAIT"),C_WHITE);
        small(c,17,151,bwt_ui_text("SPEICHER WIRD VERARBEITET","PROCESSING VAULT"),C_DIM);
        i=bw_storage_progress();if(i>100u)i=100u;
        number(num,i);put(c,17,203,num,C_GOLD);small(c,65,210,"%",C_GOLD);
        small(c,17,286,bwt_ui_text("KEINE EINGABE MÖGLICH","INPUT DISABLED"),C_DIM);
    } else if(u->page==BW_HDUI_VAULT_ERROR) {
        content_panel(c,140,166);
        heading(c,98,bwt_ui_text("SPEICHERSTOPP","VAULT STOP"),C_RED);
        small(c,17,155,bw_storage_last_error()==BW_VAULT_CORRUPT?
            bwt_ui_text("DATEN BESCHÄDIGT","DATA CORRUPTED"):
            bwt_ui_text("SPEICHER FEHLER","VAULT ERROR"),C_WHITE);
        small(c,17,185,bwt_ui_text("KEIN AUTOMATISCHER RÜCKFALL","NO AUTOMATIC FALLBACK"),C_RED);
        small(c,17,215,bwt_ui_text("KEINE WALLET FREIGEGEBEN","NO WALLET UNLOCKED"),C_DIM);
    } else if(u->page==BW_HDUI_VAULT_REPLACE_INFO) {
        content_panel(c,139,170);
        heading(c,88,bwt_ui_text("WALLET GESPEICHERT","WALLET STORED"),C_WHITE);
        small(c,17,149,bwt_ui_text("DIESES GERÄT ENTHÄLT EINE WALLET.","THIS DEVICE HOLDS A WALLET."),C_WHITE);
        small(c,17,173,bwt_ui_text("ERSETZEN IST IM ÖFFENTLICHEN","REPLACEMENT IS BLOCKED IN"),C_WHITE);
        small(c,17,197,bwt_ui_text("MENÜ GESPERRT.","THE PUBLIC MENU."),C_WHITE);
        button(c,16,395,288,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
#endif
    } else if(u->page==BW_HDUI_SOURCE){
        heading(c,85,bwt_ui_text("ENTROPIEQUELLE","ENTROPY SOURCE"),C_WHITE);
        draw_source_tiles(c);
        small(c,17,294,bwt_ui_text("PHYSISCHE WÜRFEL 1-6 EINGEBEN","ENTER PHYSICAL DICE 1-6"),C_DIM);
        if(u->last_result==BW_SESSION_FAILED && s->entropy_report.result!=BW_ENTROPY_OK) {
            small(c,17,323,bwt_ui_text("RNG STOPP. USB NEUSTART NÖTIG.","RNG STOP. USB RESTART NEEDED."),C_RED);
        }
        button(c,16,384,288,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
    } else if(u->page==BW_HDUI_REPLACE){
        content_panel(c,138,170);
        heading(c,88,bwt_ui_text("WALLET LÖSCHEN?","DELETE WALLET?"),C_RED);
        wrap(c,17,142,bwt_ui_text("DIE VORHANDENE TESTWALLET WIRD GELÖSCHT. BACKUP ZUERST PRÜFEN.",
                               "EXISTING TEST WALLET WILL BE DELETED. CHECK BACKUP FIRST."),37,4);
        button(c,16,330,288,48,bwt_ui_text("LÖSCHEN + FORTFAHREN","DELETE + CONTINUE"),C_RED);
        button(c,16,390,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_DICE){
        content_panel(c,117,45);
        heading(c,85,bwt_ui_text("WÜRFEL EINGEBEN","ENTER DICE"),C_WHITE);
        number(num,bw_session_dice_count(s));small(c,17,124,bwt_ui_text("ANZAHL / MIN 100 / MAX 256","COUNT / MIN 100 / MAX 256"),C_DIM);
        put(c,17,145,num,C_GOLD);
        for(i=0;i<6;i++){number(num,i+1);
            button(c,5+(int)(i%3)*106,170+(int)(i/3)*80,100,68,num,C_PANEL);}
        button(c,16,340,288,48,bwt_ui_text("FERTIG","DONE"),C_BLUE);
        button(c,16,400,288,42,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_WORDS){
        content_panel(c,143,200);
        number(num,u->word_page+1);heading(c,86,bwt_ui_text("BACKUP: 24 WÖRTER","BACKUP: 24 WORDS"),C_WHITE);
        small(c,17,125,bwt_ui_text("SEITE","PAGE"),C_DIM);small(c,75,125,num,C_GOLD);
        for(i=0;i<4;i++)if(bw_session_word(s,u->word_page*4+i,word,sizeof word)){
            number(num,u->word_page*4+i+1);small(c,18,170+(int)i*48,num,C_GOLD);
            put(c,61,164+(int)i*48,word,C_WHITE);
            bw_entropy_clear(word,sizeof word);}
        small(c,17,354,bwt_ui_text("FORMAT: 256 BIT / 24 WÖRTER","FORMAT: 256 BIT / 24 WORDS"),C_DIM);
        small(c,17,374,s->pending_source==BW_SESSION_SOURCE_DICE?
            bwt_ui_text("WÜRFEL: ZUFALL SELBST VERANTWORTEN","DICE: YOU CONTROL RANDOMNESS"):
            bwt_ui_text("RNG: QUELLENTESTS BESTANDEN","RNG: SOURCE TESTS PASSED"),C_DIM);
        button(c,16,398,88,52,u->word_page==0?bwt_ui_text("ABBRUCH","CANCEL"):
               bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
        button(c,216,398,88,52,u->word_page==5?bwt_ui_text("PRÜFEN","VERIFY"):
               bwt_ui_text("WEITER","NEXT"),C_BLUE);
    } else if(u->page==BW_HDUI_CHALLENGE || u->page==BW_HDUI_RECOVERY){
        unsigned idx=u->page==BW_HDUI_CHALLENGE?
            (unsigned)bw_session_challenge_index(s)+1u:(unsigned)s->recovery_step+1u;
        content_panel(c,111,93);
        heading(c,80,u->page==BW_HDUI_CHALLENGE?bwt_ui_text("BACKUP-TEILPRÜFUNG","BACKUP CHECK"):
                bwt_ui_text("RECOVERY 24 WÖRTER","RECOVER 24 WORDS"),C_WHITE);
        number(num,idx);small(c,17,119,bwt_ui_text("WORT NR.","WORD NO."),C_DIM);
        put(c,107,113,num,C_GOLD);
        small(c,17,149,bwt_ui_text("ERSTE 4 BUCHSTABEN (KURZE GANZ)","FIRST 4 LETTERS (SHORT FULL)"),C_DIM);
        put(c,17,175,u->entry,C_GOLD);
        for(i=0;i<26;i++){
            static const char *rows[4]={"ABCDEFG","HIJKLMN","OPQRSTU","VWXYZ"};
            unsigned row=i/7,col=i%7;char l[2]={rows[row][col],0};
            button(c,12+(int)col*42,216+(int)row*38,38,34,l,C_PANEL);
        }
        button(c,12,380,96,46,"DEL",C_EDGE);
        button(c,212,380,96,46,"OK",C_BLUE);
        button(c,12,438,296,38,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_ADDRESS){
        content_panel(c,117,265);
        heading(c,85,bwt_ui_text("ADRESSE MAINNET","MAINNET ADDRESS"),C_WHITE);
        small(c,17,119,u->selected_branch?bwt_ui_text("WECHSEL /1","CHANGE /1"):
              bwt_ui_text("EMPFANG /0","RECEIVE /0"),C_DIM);
        number(num,u->address_index);small(c,17,139,"INDEX",C_DIM);put(c,97,133,num,C_GOLD);
        addr[0]=0;
        if(!bw_session_address(s,u->selected_branch,u->address_index,addr,sizeof addr) ||
            !receive_address_qr(c,addr))
            small(c,67,233,bwt_ui_text("ADRESS-FEHLER","ADDRESS ERROR"),C_RED);
        memset(addr,0,sizeof addr);
        button(c,4,385,74,50,bwt_ui_text("ZWEIG","BRANCH"),C_PANEL);
        button(c,83,385,74,50,"-",C_PANEL);
        button(c,162,385,74,50,"+",C_PANEL);
        button(c,241,385,75,50,bwt_ui_text("MENÜ","MENU"),C_EDGE);
    } else if(u->page==BW_HDUI_EXPORT_CONFIRM){
        bw_visual_text(c,17,90,"SPARROW EXPORT",15,C_GOLD);
        bw_visual_sparrow(c,120,122,80);
        bw_visual_text(c,67,203,"Sparrow Wallet",24,C_WHITE);
        bw_visual_text(c,42,233,bwt_ui_text("Öffentliches Konto übertragen","Transfer public account"),12,C_DIM);
        bw_visual_round_rect(c,16,257,288,60,7,C_PANEL);
        bw_visual_stroke_rect(c,16,257,288,60,7,C_EDGE);
        bw_visual_text(c,27,267,bwt_ui_text("XPUB  FINGERPRINT  DESKRIPTOREN","XPUB  FINGERPRINT  DESCRIPTORS"),12,C_GOLD);
        bw_visual_text(c,27,288,bwt_ui_text("Private Schlüssel bleiben am Gerät.","Private keys stay on device."),12,C_WHITE);
#if defined(BWT_SD_PUBLIC_EXPORT)
        small(c,27,303,bwt_ui_text("USB ODER MICROSD (FAT32)","USB OR MICROSD (FAT32)"),C_DIM);
#elif defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        small(c,27,303,u->export_status==6u?bwt_ui_text("USB BEREIT | EINMALIG FREIGEBEN","USB READY | RELEASE ONCE"):
            bwt_ui_text("SITZUNG BEENDET | NEU ÖFFNEN","SESSION ENDED | REOPEN"),C_DIM);
#elif defined(BWT_NS_USB) && BWT_NS_USB
        small(c,27,303,bwt_ui_text("EINMALIG ÜBER USB FREIGEBEN","RELEASE ONCE OVER USB"),C_DIM);
#else
        small(c,27,303,bwt_ui_text("NUR AM GERÄT ANZEIGEN","SHOW ON DEVICE ONLY"),C_DIM);
#endif
#if defined(BWT_SD_PUBLIC_EXPORT)
        export_choice(c,16,139,false);
        export_choice(c,165,139,true);
#else
        button(c,16,330,288,54,bwt_ui_text("LOKAL FREIGEBEN","RELEASE LOCALLY"),C_GOLD);
#endif
        button(c,16,395,288,48,bwt_ui_text("ABBRECHEN","CANCEL"),C_EDGE);
    } else if(u->page==BW_HDUI_EXPORT){
        content_panel(c,116,267);
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        if(u->export_page!=4u)
#endif
        heading(c,83,bwt_ui_text("SPARROW / ÖFFENTL.","SPARROW / PUBLIC"),C_WHITE);
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        if(u->export_page==4u) {
            static const char *const labels[12]={
                "STARTED", "MAIN_CTRL", "MUXING", "PWR", "SIE_CTRL",
                "INTS_SEEN", "SIE_STATUS", "DEV_ADDR", "POLLS",
                "LAST_RESULT", "CONNECTED_SEEN", "END_REASON"
            };
            char value[11];
            heading(c,83,bwt_ui_text("USB DIAGNOSE","USB DIAGNOSTICS"),C_WHITE);
            small(c,17,111,bwt_ui_text("LOKALE USB-STATUSWERTE","LOCAL USB STATUS VALUES"),C_DIM);
            for(i=0;i<12u;++i) {
                int y=132+(int)i*21;
                hex32(value,u->usb_diag[i]);
                small(c,17,y,labels[i],C_DIM);
                small(c,184,y,value,C_GOLD);
            }
            memset(value,0,sizeof value);
        } else
#endif
        if(!bw_session_public(s,&pub))small(c,17,125,bwt_ui_text("NICHT FREIGEGEBEN","NOT RELEASED"),C_RED);
        else if(u->export_page==0){
            small(c,17,124,"MAINNET BIP84  M/84H/0H/0H",C_DIM);
            small(c,17,159,bwt_ui_text("MASTER-FINGERABDRUCK","MASTER FINGERPRINT"),C_DIM);
            put(c,17,183,pub.master_fingerprint,C_GOLD);
#if defined(BWT_SD_PUBLIC_EXPORT)
            if(u->export_sd) {
                const char *status=u->sd_status==BW_SD_SAVED?bwt_ui_text("EXPORT GESPEICHERT","EXPORT SAVED"):
                    u->sd_status==BW_SD_IO_ERROR?bwt_ui_text("SD-EXPORT ABGEBROCHEN","SD EXPORT FAILED"):
                    bwt_ui_text("EXPORT WIRD GESPEICHERT","SAVING EXPORT");
                small(c,17,226,status,u->sd_status==BW_SD_SAVED?C_GOLD:C_WHITE);
                if(u->sd_status==BW_SD_SAVED) {
                    small(c,17,253,bwt_ui_text("ORDNER","FOLDER"),C_DIM);
                    small(c,90,253,u->sd_directory,C_WHITE);
                    small(c,17,276,"SPARROW-DESCRIPTOR.TXT",C_DIM);
                    wrap(c,17,306,u->export_hash,37,3);
                } else if(u->sd_status==BW_SD_IO_ERROR) {
                    small(c,17,253,bwt_ui_text("FAT32-KARTE UND PLATZ PRÜFEN","CHECK FAT32 CARD AND SPACE"),C_DIM);
                }
            } else
#endif
            {
#if defined(BWT_NS_USB) && BWT_NS_USB
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
            small(c,17,226,u->export_status==2?bwt_ui_text("FREIGEGEBEN | WARTE AUF PC","RELEASED | WAITING FOR PC"):
                u->export_status==5?bwt_ui_text("PUBLIC DATEN AN USB ÜBERGEBEN","PUBLIC DATA SENT TO USB"):
                u->export_status==3?bwt_ui_text("SITZUNG BEENDET | NEU ÖFFNEN","SESSION ENDED | REOPEN"):
                u->export_status==4?bwt_ui_text("USB FEHLER / ABGEBROCHEN","USB ERROR / CANCELLED"):
                bwt_ui_text("KEINE EXPORTFREIGABE","EXPORT NOT RELEASED"),C_DIM);
#else
            small(c,17,226,u->export_status==2?bwt_ui_text("USB: PUBLIC DATEN BEREIT","USB: PUBLIC DATA READY"):
                u->export_status==3?bwt_ui_text("USB BEENDET - AM PC PRÜFEN","USB ENDED - CHECK PC"):
                u->export_status==4?bwt_ui_text("USB FEHLER / ABGEBROCHEN","USB ERROR / CANCELLED"):
                bwt_ui_text("USB VORBEREITUNG","PREPARING USB"),C_DIM);
#endif
            small(c,17,253,bwt_ui_text("PAKET SHA-256 MIT PC VERGLEICHEN","COMPARE PACKAGE SHA-256 ON PC"),C_DIM);
            wrap(c,17,280,u->export_hash,37,3);
#else
            small(c,17,226,bwt_ui_text("NUR AM GERÄT. KEIN USB EXPORT.","DEVICE ONLY. NO USB EXPORT."),C_DIM);
#endif
            }
        } else {
            const char *label=u->export_page==1?bwt_ui_text("KONTO XPUB","ACCOUNT XPUB"):
                u->export_page==2?bwt_ui_text("EMPFANGSDESKRIPTOR","RECEIVE DESCRIPTOR"):
                bwt_ui_text("WECHSELDESKRIPTOR","CHANGE DESCRIPTOR");
            const char *data=u->export_page==1?pub.account_tpub:
                u->export_page==2?pub.receive_descriptor:
                pub.change_descriptor;
            small(c,17,127,label,C_GOLD);wrap(c,17,155,data,37,11);
        }
        button(c,8,398,92,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
        button(c,109,398,102,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
        button(c,220,398,92,48,bwt_ui_text("WEITER","NEXT"),C_BLUE);
        memset(&pub,0,sizeof pub);
    } else if(u->page==BW_HDUI_UPDATE){
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        heading(c,85,"FIRMWARE-UPDATE",C_WHITE);
        content_panel(c,117,190);
        if(u->update_route==BW_UPDATE_AB) {
            small(c,17,139,bwt_ui_text("MICROSD  /  ZWEI FIRMWAREPLÄTZE","MICROSD / TWO FIRMWARE SLOTS"),C_GOLD);
            small(c,17,180,bwt_ui_text("BITNERYV.UPD AUF KARTE LEGEN.","PUT BITNERYV.UPD ON CARD."),C_WHITE);
            small(c,17,210,bwt_ui_text("WALLET WIRD VOR DEM NEUSTART","WALLET WILL BE LOCKED"),C_WHITE);
            small(c,17,232,bwt_ui_text("GESPERRT. DER STARTMANAGER","BEFORE RESTART. BOOTLOADER"),C_WHITE);
            small(c,17,254,bwt_ui_text("PRÜFT DAS SIGNIERTE PAKET.","CHECKS SIGNED PACKAGE."),C_WHITE);
            if(s->public_only && s->backup_checked && s->phase==BW_SESSION_WALLET_READY)
                button(c,16,324,288,52,bwt_ui_text("WARTUNG STARTEN","START MAINTENANCE"),C_BLUE);
        } else {
            small(c,17,139,bwt_ui_text("USB  /  EIN FIRMWAREPLATZ","USB / ONE FIRMWARE SLOT"),C_GOLD);
            small(c,17,180,bwt_ui_text("SIGNIERTES UPDATE PER USB.","SIGNED UPDATE VIA USB."),C_WHITE);
#if defined(BWT_SD_PUBLIC_EXPORT)
            small(c,17,218,bwt_ui_text("MICROSD: SPARROW-EXPORT","MICROSD: SPARROW EXPORT"),C_WHITE);
#endif
        }
        button(c,16,398,288,48,bwt_ui_text("ZURÜCK","BACK"),C_EDGE);
#endif
    } else if(u->page==BW_HDUI_FIRMWARE){
        content_panel(c,117,266);
        heading(c,85,bwt_ui_text("FIRMWARE-PRÜFUNG","FIRMWARE CHECK"),C_WHITE);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(u->firmware_page) {
            small(c,17,130,bwt_ui_text("LOKALE STATUSWERTE","LOCAL STATUS VALUES"),C_DIM);
            small(c,17,165,core->boot.secure_boot_enabled?
                bwt_ui_text("SECURE BOOT: AKTIV","SECURE BOOT: ON"):
                bwt_ui_text("SECURE BOOT: NICHT AKTIV","SECURE BOOT: OFF"),C_WHITE);
            small(c,17,191,core->boot.debug_disabled?
                bwt_ui_text("DEBUG: DEAKTIVIERT","DEBUG: OFF"):
                bwt_ui_text("DEBUG: AKTIV","DEBUG: ON"),C_WHITE);
            small(c,17,217,core->boot.boundary_readback_ok?
                bwt_ui_text("TZ-GRENZE: LIVE OK","TZ BOUNDARY: LIVE OK"):
                bwt_ui_text("TZ-GRENZE: FEHLER","TZ BOUNDARY: FAIL"),C_WHITE);
            small(c,17,243,core->boot.selftests_ok?
                bwt_ui_text("STARTTESTS: OK","BOOT TESTS: OK"):
                bwt_ui_text("STARTTESTS: FEHLER","BOOT TESTS: FAIL"),C_WHITE);
            small(c,17,269,s->entropy_report.blocks==BW_ENTROPY_BLOCKS &&
                s->entropy_report.result==BW_ENTROPY_OK?
                bwt_ui_text("RNG: HARDWARETESTS BESTANDEN","RNG: HARDWARE TESTS PASSED"):
                s->generated_dice_count>=BW_ENTROPY_DICE_MIN?
                bwt_ui_text("WÜRFEL: LOKAL EINGEGEBEN","DICE: ENTERED LOCALLY"):
                s->entropy_report.result!=BW_ENTROPY_OK?
                bwt_ui_text("RNG: TEST FEHLER","RNG: TEST FAILED"):
                bwt_ui_text("RNG: KEIN SEED-TESTBERICHT","RNG: NO SEED TEST REPORT"),C_WHITE);
            bool complete=ehr_measurement_complete(&u->diagnostics);
            small(c,17,289,complete?
                bwt_ui_text("EHR-MESSUNG: 512 BLÖCKE","EHR MEASURE: 512 BLOCKS"):
                bwt_ui_text("EHR-MESSUNG: UNVOLLSTÄNDIG","EHR MEASURE: INCOMPLETE"),C_WHITE);
            draw_rng_status(c,309,&u->diagnostics,complete);
        } else {
#endif
        if(bw_session_firmware(s,&fw)){
            small(c,17,129,fw.passed?bwt_ui_text("INTEGRITÄT OK","INTEGRITY OK"):
                  bwt_ui_text("PRÜFUNG FEHLER","CHECK FAILED"),fw.passed?C_GREEN:C_RED);
            small(c,17,157,bwt_ui_text("SHA-256 / LOKAL, KEINE ATTESTIERUNG","SHA-256 / LOCAL, NO ATTESTATION"),C_DIM);
            wrap(c,17,187,fw.hash_hex,37,3);
            small(c,17,269,fw.text_matches?bwt_ui_text("TEXT: GLEICH","TEXT: MATCH"):
                  bwt_ui_text("TEXT: ABWEICHUNG","TEXT: MISMATCH"),C_WHITE);
            small(c,17,291,fw.ns_matches?bwt_ui_text("NS: GLEICH","NS: MATCH"):
                  bwt_ui_text("NS: ABWEICHUNG","NS: MISMATCH"),C_WHITE);
            small(c,17,317,core->boot.secure_boot_enabled?
                bwt_ui_text("SECURE BOOT: AKTIV","SECURE BOOT: ON"):
                bwt_ui_text("SECURE BOOT: NICHT AKTIV","SECURE BOOT: OFF"),C_DIM);
        } else small(c,17,130,bwt_ui_text("PRÜFUNG NICHT VERFÜGBAR","CHECK UNAVAILABLE"),C_RED);
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        if(u->update_route!=BW_UPDATE_UNKNOWN)
            button(c,16,348,288,38,bwt_ui_text("FIRMWARE-UPDATE","FIRMWARE UPDATE"),C_PANEL);
#endif
#if defined(BWT_NS_USB) && BWT_NS_USB && !BWT_BOOT_POLICY_PRODUCTION
        if(!s->has_wallet) {
            button(c,16,348,140,38,"TEST: TZ STOPP",C_EDGE);
            button(c,164,348,140,38,bwt_ui_text("TEST: USB STOPP","TEST: USB STOP"),C_EDGE);
        }
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
        }
        button(c,16,398,138,48,u->firmware_page?"HASH":"STATUS",C_EDGE);
        button(c,166,398,138,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
#else
        button(c,16,398,288,48,bwt_ui_text("MENÜ","MENU"),C_EDGE);
#endif
    }
    bw_entropy_clear(word,sizeof word);
    (void)now;u->dirty=false;
}
void bw_wallet_hd_ui_frame_presented(bw_wallet_hd_ui *u,uint32_t now) {
    if(!u || !u->session)return;
#if defined(BWT_SD_PUBLIC_EXPORT)
    if(u->page==BW_HDUI_EXPORT_CONFIRM || u->page==BW_HDUI_EXPORT)u->export_presented=true;
#endif
#if defined(BWT_PERSISTENT_VAULT) && BWT_PERSISTENT_VAULT
    if(manage_gate_page(u))u->manage_presented=true;
    if(u->page==BW_HDUI_UPDATE)u->update_presented=true;
#endif
    if(u->page==BW_HDUI_DIAGNOSTICS && u->diagnostics.state==BW_DIAG_RUNNING)
        u->diagnostics_presented=true;
    if(u->page==BW_HDUI_WORDS)
        bw_session_local_page_presented(u->session,u->word_page,now);
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(u->page==BW_HDUI_SIGNING) {
        if(u->sign_phase==BW_HD_SIGN_REVIEW &&
           u->sign_review.output_count &&
           u->sign_page<=(unsigned)u->sign_review.output_count+1u)
            u->sign_seen|=(uint16_t)(1u<<u->sign_page);
        else if(u->sign_phase==BW_HD_SIGN_BUSY)u->sign_busy_presented=true;
    }
#endif
}
