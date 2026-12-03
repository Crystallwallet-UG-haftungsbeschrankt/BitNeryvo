#include "wallet_ui.h"
#include "../assets/brand_emblem_46x51.h"
#include "../assets/fonts/bw_font_noto.h"

#include <string.h>

enum { BLACK=0x0000, NAVY=0x0822, PANEL=0x10a3, EDGE=0x4a49,
       WHITE=0xffff, GRAY=0xb596, GOLD=0xfd20, CYAN=0x4e9f,
       GREEN=0x3e27, RED=0xf9a4 };

static void erase_entry(bw_wallet_ui *ui) {
    volatile char *p = (volatile char *)ui->entry;
    for (unsigned i=0; i<sizeof ui->entry; ++i) p[i]=0;
    ui->entry_len=0;
}
static void set_page(bw_wallet_ui *ui, bw_wallet_page page) {
    if (ui->page != page) {
        ui->page=page; ui->dirty=true;
        ui->require_release=true; ui->release_polls=0;
    }
}
static void status_page(bw_wallet_ui *ui) {
    bw_wallet_state s=ui->core->state;
    if (s==BW_WALLET_BLOCKED) set_page(ui,BW_UI_GATE);
    else if (s==BW_WALLET_PIN_NEW || s==BW_WALLET_PIN_CONFIRM ||
             s==BW_WALLET_LOCKED || s==BW_WALLET_THROTTLED) set_page(ui,BW_UI_PIN);
    else if (s==BW_WALLET_SEED_SHOW) set_page(ui,BW_UI_WORDS);
    else if (s==BW_WALLET_BACKUP_CHECK) set_page(ui,BW_UI_CHALLENGE);
    else if (s==BW_WALLET_RECOVERY) set_page(ui,BW_UI_RECOVERY);
    else set_page(ui,BW_UI_HOME);
}

void bw_wallet_ui_init(bw_wallet_ui *ui, bw_wallet_core *core, uint32_t now_ms) {
    if (!ui) return;
    memset(ui,0,sizeof *ui);
    ui->core=core;
    ui->page=BW_UI_BOOT;
    ui->observed_state=core ? core->state : BW_WALLET_BLOCKED;
    ui->started_ms=now_ms;
    ui->require_release=true;
    ui->dirty=true;
}

static void sync_state(bw_wallet_ui *ui) {
    if (ui->core->state==ui->observed_state) return;
    erase_entry(ui);
    ui->observed_state=ui->core->state;
    ui->require_release=true;
    ui->release_polls=0;
    ui->dirty=true;
    if (ui->page!=BW_UI_BOOT) status_page(ui);
}

static bool hit(uint16_t x,uint16_t y,uint16_t bx,uint16_t by,uint16_t w,uint16_t h) {
    return x>=bx && y>=by && (uint32_t)x<(uint32_t)bx+w && (uint32_t)y<(uint32_t)by+h;
}
static void pin_touch(bw_wallet_ui *ui,uint32_t now,uint16_t x,uint16_t y) {
    if (ui->core->state==BW_WALLET_THROTTLED) return;
    if (hit(x,y,20,410,280,46)) {
        if (ui->entry_len < BW_WALLET_PIN_MIN) return;
        if (ui->core->state==BW_WALLET_PIN_NEW)
            ui->last_result=bw_wallet_local_pin_begin(ui->core,ui->entry,ui->entry_len,now);
        else if (ui->core->state==BW_WALLET_PIN_CONFIRM)
            ui->last_result=bw_wallet_local_pin_confirm(ui->core,ui->entry,ui->entry_len,now);
        else
            ui->last_result=bw_wallet_local_unlock(ui->core,ui->entry,ui->entry_len,now);
        erase_entry(ui);
        status_page(ui);
        ui->dirty=true;
        return;
    }
    if (hit(x,y,224,346,76,42)) {
        if (ui->entry_len) ui->entry[--ui->entry_len]=0;
        ui->dirty=true;
        return;
    }
    if (y<190 || y>=400) return;
    unsigned row=(unsigned)(y-190)/52u, col=(unsigned)(x-20)/100u;
    if (x<20 || x>=300 || row>3 || col>2) return;
    if (!hit(x,y,(uint16_t)(20+col*100),(uint16_t)(190+row*52),80,42)) return;
    unsigned n=row==3 ? (col==1 ? 0u : 10u) : row*3u+col+1u;
    if (n<=9 && ui->entry_len<BW_WALLET_PIN_MAX) {
        ui->entry[ui->entry_len++]=(char)('0'+n);
        ui->entry[ui->entry_len]=0;
        ui->dirty=true;
    }
}
static void action_touch(bw_wallet_ui *ui,uint32_t now,uint16_t x,uint16_t y) {
    if (ui->page==BW_UI_PIN) { pin_touch(ui,now,x,y); return; }
    if (ui->page==BW_UI_HOME) {
        if (hit(x,y,20,186,280,58)) {
            ui->word_page=0;
            ui->last_result=bw_wallet_local_fixture_begin(ui->core,now);
        } else if (hit(x,y,20,258,280,58))
            ui->last_result=bw_wallet_local_recovery_begin(ui->core,now);
        else if (hit(x,y,20,330,280,58)) { bw_wallet_lock(ui->core); erase_entry(ui); }
    } else if (ui->page==BW_UI_WORDS) {
        if (hit(x,y,20,396,126,58)) {
            if (ui->word_page>0) --ui->word_page;
            else bw_wallet_local_cancel(ui->core);
        }
        else if (hit(x,y,174,396,126,58)) {
            if (ui->word_page<3) ++ui->word_page;
            else ui->last_result=bw_wallet_local_backup_begin(ui->core,now);
        }
    } else if (ui->page==BW_UI_CHALLENGE || ui->page==BW_UI_RECOVERY) {
        if (hit(x,y,20,414,280,40)) { bw_wallet_local_cancel(ui->core); status_page(ui); ui->dirty=true; return; }
        bw_wallet_word answer=BW_WALLET_WORD_INVALID;
        if (hit(x,y,20,266,280,60)) answer=BW_WALLET_WORD_ABANDON;
        else if (hit(x,y,20,338,280,60)) answer=BW_WALLET_WORD_ART;
        if (answer!=BW_WALLET_WORD_INVALID) {
            ui->last_result=ui->page==BW_UI_CHALLENGE ?
                bw_wallet_local_backup_answer(ui->core,answer,now) :
                bw_wallet_local_recovery_answer(ui->core,answer,now);
        }
    }
    status_page(ui);
    ui->dirty=true;
}

void bw_wallet_ui_tick(bw_wallet_ui *ui,uint32_t now_ms,bool contact,uint16_t x,uint16_t y) {
    if (!ui || !ui->core) return;
    bw_wallet_tick(ui->core,now_ms);
    sync_state(ui);
    if (ui->core->state==BW_WALLET_THROTTLED &&
        (uint32_t)(now_ms-ui->last_countdown_ms)>=1000u) {
        ui->last_countdown_ms=now_ms;
        ui->dirty=true;
    }
    if (ui->page==BW_UI_BOOT) {
        if ((uint32_t)(now_ms-ui->started_ms)<2600u) {
            ui->touch_down=contact;
            if (contact) ui->release_polls=0;
            return;
        }
        status_page(ui);
    }
    if (!contact && ui->require_release) {
        if (ui->release_polls<5u) ++ui->release_polls;
        if (ui->release_polls>=5u) ui->require_release=false;
    }
    if (contact) ui->release_polls=0;
    if (contact && !ui->touch_down && !ui->require_release &&
        (uint32_t)(now_ms-ui->last_touch_ms)>=120u) {
        ui->last_touch_ms=now_ms;
        action_touch(ui,now_ms,x,y);
        sync_state(ui);
        /* One physical press performs at most one visible action, including
           word-page and challenge-step changes within the same core state. */
        ui->require_release=true;
        ui->release_polls=0;
    }
    ui->touch_down=contact;
}

static void rect(const bw_wallet_canvas *c,uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color) {
    c->rect(c->ctx,x,y,w,h,color);
}
static void small(const bw_wallet_canvas *c,uint16_t x,uint16_t y,const char *s,uint16_t color) {
    c->small(c->ctx,x,y,s,color);
}
static void large(const bw_wallet_canvas *c,uint16_t x,uint16_t y,const char *s,uint16_t color) {
    c->text(c->ctx,x,y,s,color);
}
static void button(const bw_wallet_canvas *c,uint16_t x,uint16_t y,uint16_t w,uint16_t h,
                   const char *label,uint16_t fill,uint16_t color) {
    rect(c,x,y,w,h,EDGE);
    rect(c,x+1,y+1,w-2,h-2,fill);
    unsigned len=0;
    while (label[len] && len<52u) ++len;
    if (len*BW_FONT_LARGE_ADVANCE+16u<=w && h>=32u)
        large(c,(uint16_t)(x+(w-len*BW_FONT_LARGE_ADVANCE)/2u),
              (uint16_t)(y+(h-BW_FONT_LARGE_HEIGHT)/2u),label,color);
    else if (len*BW_FONT_SMALL_ADVANCE<=w)
        small(c,(uint16_t)(x+(w-len*BW_FONT_SMALL_ADVANCE)/2u),
              (uint16_t)(y+(h-BW_FONT_SMALL_HEIGHT)/2u),label,color);
}
static void header(const bw_wallet_canvas *c,const bw_wallet_ui *ui) {
    rect(c,0,0,320,55,NAVY);
    if (c->mono) c->mono(c->ctx,12,3,BW_BRAND_WIDTH,BW_BRAND_HEIGHT,bw_brand_emblem_bits,WHITE);
    large(c,68,8,"BITNERYVO",WHITE);
    small(c,70,35,"ENTWICKLUNGSMODUS",GOLD);
    rect(c,0,55,320,2,GOLD);
    (void)ui;
}
static void footer(const bw_wallet_canvas *c,const bw_wallet_ui *ui) {
    rect(c,0,464,320,16,NAVY);
    small(c,10,466,ui->core->boot.dev_flash ?
          "TESTWALLET - FLASH DEMO" : "TESTWALLET - RAM ONLY",GRAY);
    small(c,225,466,!ui->core->boot.boot_status_known ? "BOOT: ?" :
          (ui->core->boot.secure_boot_enabled ? "BOOT: AN" : "BOOT: AUS"),GOLD);
}
static void boot_emblem(const bw_wallet_canvas *c) {
    for (unsigned row=0;row<BW_BRAND_HEIGHT;++row) {
        for (unsigned col=0;col<BW_BRAND_WIDTH;++col) {
            unsigned byte=row*((BW_BRAND_WIDTH+7u)/8u)+col/8u;
            if (bw_brand_emblem_bits[byte] & (0x80u>>(col%8u)))
                rect(c,(uint16_t)(114u+col*2u),(uint16_t)(103u+row*2u),2,2,WHITE);
        }
    }
}
static void decimal(char *out,unsigned value) {
    if (value>=10) {out[0]=(char)('0'+value/10);out[1]=(char)('0'+value%10);out[2]=0;}
    else {out[0]=(char)('0'+value);out[1]=0;}
}
static void decimal3(char *out,unsigned value) {
    if (value>=100u) {out[0]=(char)('0'+value/100u);out[1]=(char)('0'+(value/10u)%10u);out[2]=(char)('0'+value%10u);out[3]=0;}
    else decimal(out,value);
}
static void draw_pin(const bw_wallet_canvas *c,const bw_wallet_ui *ui,uint32_t now) {
    const char *title=ui->core->state==BW_WALLET_PIN_NEW ? "TEST-PIN FESTLEGEN" :
                      ui->core->state==BW_WALLET_PIN_CONFIRM ? "PIN WIEDERHOLEN" :
                      ui->core->state==BW_WALLET_THROTTLED ? "BITTE WARTEN" : "LOKAL ENTSPERREN";
    large(c,20,74,title,WHITE);
    small(c,20,106,"6-12 ZIFFERN - NUR IM RAM",GRAY);
    if (ui->core->state==BW_WALLET_THROTTLED) {
        char n[4]; unsigned seconds=(bw_wallet_wait_ms(ui->core,now)+999u)/1000u;
        decimal3(n,seconds); small(c,20,144,"WARTEZEIT SEKUNDEN",GOLD); large(c,245,140,n,GOLD);
    } else {
        char mask[BW_WALLET_PIN_MAX+1u];
        for (unsigned i=0;i<ui->entry_len;++i) mask[i]='*';
        mask[ui->entry_len]=0;
        rect(c,20,132,280,42,PANEL); small(c,30,148,mask,WHITE);
        for (unsigned row=0;row<4;++row) for(unsigned col=0;col<3;++col) {
            char digit[2]={0,0};
            if (row==3) { if(col!=1) continue; digit[0]='0'; }
            else digit[0]=(char)('1'+row*3+col);
            button(c,(uint16_t)(20+col*100),(uint16_t)(190+row*52),80,42,digit,PANEL,WHITE);
        }
        button(c,224,346,76,42,"DEL",PANEL,GOLD);
        button(c,20,410,280,46,"WEITER",GOLD,BLACK);
    }
    if (ui->last_result==BW_WALLET_MISMATCH || ui->last_result==BW_WALLET_BAD_INPUT)
        small(c,20,178,"EINGABE NICHT UEBEREINSTIMMEND",RED);
}
static void draw_home(const bw_wallet_canvas *c,const bw_wallet_ui *ui) {
    large(c,20,76,"BITCOIN HD",WHITE);
    small(c,20,98,"OEFFENTLICHE TESTWALLET",GRAY);
    small(c,20,110,ui->core->backup_verified?"BACKUP-TEST: BESTANDEN":"BACKUP-TEST: OFFEN",ui->core->backup_verified?GREEN:GOLD);
    small(c,20,130,"ECHTE SEED-ERZEUGUNG: GESPERRT",RED);
    small(c,20,149,"SIGNIEREN: GESPERRT",RED);
    small(c,20,166,ui->core->boot.debug_disabled?"DEBUG: AUS (READBACK)":"DEBUG: AN (READBACK)",GOLD);
    button(c,20,186,280,58,"24 TESTWOERTER",PANEL,WHITE);
    button(c,20,258,280,58,"RECOVERY-TEST",PANEL,WHITE);
    button(c,20,330,280,58,"SPERREN",PANEL,WHITE);
}
static void draw_words(const bw_wallet_canvas *c,bw_wallet_ui *ui,uint32_t now) {
    large(c,20,75,"24 TESTWOERTER",WHITE);
    small(c,20,108,"OEFFENTLICHE FIXTURE - KEIN SEED",RED);
    for (unsigned i=0;i<6;++i) {
        unsigned index=(unsigned)ui->word_page*6u+i;
        const char *word=bw_wallet_fixture_word(ui->core,index,now);
        if (!word) { ui->dirty=true; return; }
        char label[4]; decimal(label,index+1u);
        small(c,24,(uint16_t)(152+i*36u),label,GOLD);
        large(c,62,(uint16_t)(148+i*36u),word,WHITE);
    }
    button(c,20,396,126,58,ui->word_page==0?"ABBRUCH":"ZURUECK",PANEL,WHITE);
    button(c,174,396,126,58,ui->word_page==3?"BACKUP-TEST":"WEITER",GOLD,BLACK);
}
static void draw_choice(const bw_wallet_canvas *c,const bw_wallet_ui *ui) {
    bool backup=ui->page==BW_UI_CHALLENGE;
    large(c,20,78,backup?"BACKUP-TEST":"RECOVERY-TEST",WHITE);
    small(c,20,110,"NUR OEFFENTLICHE TESTWORTE",RED);
    uint32_t index=backup?bw_wallet_challenge_index(ui->core):ui->core->recovery_step;
    if (index<24u) {
        char n[3]; decimal(n,(unsigned)index+1u);
        small(c,20,162,"WORT NUMMER",GRAY);
        large(c,180,155,n,GOLD);
    }
    small(c,20,222,"WAEHLE DAS TESTWORT",WHITE);
    button(c,20,266,280,60,"ABANDON",PANEL,WHITE);
    button(c,20,338,280,60,"ART",PANEL,WHITE);
    if (ui->last_result==BW_WALLET_MISMATCH)
        small(c,20,405,"FALSCH - ERNEUT VERSUCHEN",RED);
    button(c,20,414,280,40,"ABBRECHEN",NAVY,GRAY);
}

void bw_wallet_ui_draw(bw_wallet_ui *ui,const bw_wallet_canvas *c,uint32_t now) {
    if (!ui || !ui->core || !c || !c->clear || !c->rect || !c->text || !c->small) return;
    c->clear(c->ctx,BLACK);
    if (ui->page==BW_UI_BOOT) {
        boot_emblem(c);
        large(c,106,225,"BITNERYVO",WHITE);
        rect(c,88,262,144,2,GOLD);
        small(c,88,280,"BITCOIN WALLET TEST",GOLD);
        small(c,100,320,"VERSION 0.3 TEST",GRAY);
        small(c,48,432,ui->core->boot.dev_flash ?
              "ENTWICKLUNGSMODUS - FLASH DEMO" :
              "ENTWICKLUNGSMODUS - RAM DEMO",GRAY);
        ui->dirty=false; return;
    }
    header(c,ui);
    if (ui->page==BW_UI_GATE) {
        large(c,20,84,"SICHERHEITSSTOPP",RED);
        small(c,20,124,"BOOT-GATES NICHT ERFUELLT",WHITE);
        small(c,20,151,"KEIN WALLET-ZUGRIFF",RED);
        small(c,20,190,"SECURE BOOT STATUS:",GRAY);
        small(c,20,209,ui->core->boot.boot_status_known ?
              (ui->core->boot.secure_boot_enabled?"AN (READBACK)":"AUS (READBACK)") :
              "UNBEKANNT",GOLD);
        small(c,20,248,"USB MUSS DEAKTIVIERT SEIN",GRAY);
        small(c,20,267,ui->core->boot.dev_flash ?
              "FLASH-DEMO GRENZTEST NOETIG" : "RAM- UND GRENZTEST NOETIG",GRAY);
    } else if (ui->page==BW_UI_PIN) draw_pin(c,ui,now);
    else if (ui->page==BW_UI_HOME) draw_home(c,ui);
    else if (ui->page==BW_UI_WORDS) draw_words(c,ui,now);
    else draw_choice(c,ui);
    footer(c,ui);
    ui->dirty=false;
}
