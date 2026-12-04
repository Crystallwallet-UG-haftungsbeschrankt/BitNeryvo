/* SPDX-License-Identifier: Apache-2.0
 * Independent bounded implementation of JESD216 fields. References:
 * Zephyr v4.2.0 drivers/flash/jesd216.{c,h} (Apache-2.0), Linux v6.16
 * drivers/mtd/spi-nor/sfdp.{c,h} for published SMPT descriptor definitions.
 * No Linux code is incorporated. */
#include "bn_flash_profile.h"
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
#include "pico.h"
#define RF(name) __no_inline_not_in_flash_func(name)
#else
#define RF(name) name
#endif

typedef struct {uint32_t bp,sp;uint8_t bl,sl,minor;} tables;
static void RF(clear_bytes)(void *p,size_t n){uint8_t *b=(uint8_t*)p;while(n--)*b++=0;}
static uint32_t RF(le32)(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint32_t RF(pointer24)(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);}
static bn_sfdp_status RF(header_count)(const uint8_t *h,uint8_t *count){
    if(le32(h)!=UINT32_C(0x50444653) || h[5]!=1 || h[7]!=0xff)return BN_SFDP_HEADER;
    if(h[6]>=BN_SFDP_MAX_HEADERS)return BN_SFDP_BOUNDS;
    *count=(uint8_t)(h[6]+1u);return BN_SFDP_OK;
}
static bn_sfdp_status RF(find_tables)(const bn_sfdp_capture *c,tables *t){
    uint8_t count=0;bn_sfdp_status status=header_count(c->header,&count);
    if(status!=BN_SFDP_OK)return status;
    if(count!=c->header_count || c->reserved)return BN_SFDP_HEADER;
    clear_bytes(t,sizeof *t);
    bool found=false,smpt=false;
    if(c->parameter_headers[0]!=0 || c->parameter_headers[7]!=0xff)return BN_SFDP_PARAMETER;
    for(unsigned i=0;i<count;++i){
        const uint8_t *h=c->parameter_headers+i*8u;
        uint32_t ptr=pointer24(h+4),bytes=(uint32_t)h[3]*4u;
        if(!bytes || (ptr&3u) || ptr<8u+8u*count || ptr>UINT32_C(0x1000000)-bytes)return BN_SFDP_BOUNDS;
        unsigned id=(unsigned)h[0]|((unsigned)h[7]<<8);
        if(id==0xff00u){
            if(h[2]!=1 || h[3]<9 || h[3]>20)return BN_SFDP_PARAMETER;
            /* Timing/page fields were introduced in JESD216A (revision1.5). */
            if(h[3]>9 && h[1]<5)return BN_SFDP_PARAMETER;
            if(found && h[1]==t->minor && bytes==t->bl && ptr!=t->bp)return BN_SFDP_PARAMETER;
            if(!found || h[1]>t->minor || (h[1]==t->minor && bytes>t->bl)){
                t->bp=ptr;t->bl=(uint8_t)bytes;t->minor=h[1];found=true;
            }
        }else if(id==0xff81u){
            if(smpt || h[2]!=1 || h[3]<2 || h[3]>17)return BN_SFDP_TOPOLOGY;
            t->sp=ptr;t->sl=(uint8_t)bytes;smpt=true;
        }
    }
    if(!found)return BN_SFDP_PARAMETER;
    if(smpt && t->bp<t->sp+t->sl && t->sp<t->bp+t->bl)return BN_SFDP_BOUNDS;
    return BN_SFDP_OK;
}

bn_sfdp_status RF(bn_sfdp_collect)(bn_sfdp_read_fn read,void *context,bn_sfdp_capture *out){
    if(!read || !out)return BN_SFDP_BAD_ARGUMENT;
    clear_bytes(out,sizeof *out);
    if(!read(context,0,out->header,8))return BN_SFDP_IO;
    bn_sfdp_status result=header_count(out->header,&out->header_count);
    if(result!=BN_SFDP_OK)return result;
    if(!read(context,8,out->parameter_headers,(size_t)out->header_count*8u))return BN_SFDP_IO;
    tables t;result=find_tables(out,&t);if(result!=BN_SFDP_OK)return result;
    if(!read(context,t.bp,out->bfpt,t.bl))return BN_SFDP_IO;
    out->bfpt_bytes=t.bl;
    if(t.sl){if(!read(context,t.sp,out->smpt,t.sl))return BN_SFDP_IO;out->smpt_bytes=t.sl;}
    return BN_SFDP_OK;
}

static bn_sfdp_status RF(static_map)(const bn_sfdp_capture *c,uint8_t erase_mask){
    uint32_t descriptor=le32(c->smpt);
    /* No detection commands, no unselected configurations: sole map0, END. */
    if((descriptor&3u)!=3u || ((descriptor>>8)&255u)!=0)return BN_SFDP_TOPOLOGY;
    uint32_t regions=((descriptor>>16)&255u)+1u;
    if(regions>16 || c->smpt_bytes!=4u*(regions+1u))return BN_SFDP_TOPOLOGY;
    uint64_t size=0;
    for(uint32_t i=0;i<regions;++i){
        uint32_t region=le32(c->smpt+4u*(i+1u));
        uint64_t bytes=((uint64_t)(region>>8)+1u)*256u;
        if(!(region&erase_mask) || bytes%4096u)return BN_SFDP_TOPOLOGY;
        size+=bytes;if(size>UINT32_C(0x1000000))return BN_SFDP_TOPOLOGY;
    }
    return size==UINT32_C(0x1000000)?BN_SFDP_OK:BN_SFDP_TOPOLOGY;
}

static bool RF(measured_puya_legacy)(const bn_sfdp_capture *c,const tables *t,uint32_t jedec){
    /* Public 2026-12-04 SFDP measurement, not an identity-only allowlist.
     * Only the absent page-size/timing fields are supplemented from Puya's
     * primary PY25Q128HA V2.3 datasheet (5.4/10.30). All parsed fields must
     * still pass independently, including any sector map. */
    static const uint8_t expected[36]={
        0xe5,0x20,0xf9,0xff,0xff,0xff,0xff,0x07,0x44,0xeb,0x08,0x6b,
        0x08,0x3b,0x80,0xbb,0xfe,0xff,0xff,0xff,0xff,0xff,0x00,0xff,
        0xff,0xff,0x44,0xeb,0x0c,0x20,0x0f,0x52,0x10,0xd8,0x00,0x81};
    if(jedec!=UINT32_C(0x852018) || t->bl!=36 || t->minor!=0)return false;
    for(size_t i=0;i<sizeof expected;++i)if(c->bfpt[i]!=expected[i])return false;
    return true;
}

bn_sfdp_status RF(bn_sfdp_validate)(const bn_sfdp_capture *c,uint32_t jedec,bn_flash_profile *out){
    if(!out)return BN_SFDP_BAD_ARGUMENT;
    clear_bytes(out,sizeof *out);
    if(!c || jedec==0 || jedec>=UINT32_C(0xffffff))return BN_SFDP_BAD_ARGUMENT;
    tables t;bn_sfdp_status result=find_tables(c,&t);if(result!=BN_SFDP_OK)return result;
    if(c->bfpt_bytes!=t.bl || c->smpt_bytes!=t.sl)return BN_SFDP_BOUNDS;
    uint32_t dw1=le32(c->bfpt),density=le32(c->bfpt+4);
    /* 128 Mbit only; accept both JESD216 density encodings without shifts from
     * untrusted exponents. This is the existing physical 16-MiB layout limit. */
    if(density!=UINT32_C(0x07ffffff) && density!=UINT32_C(0x8000001b))return BN_SFDP_CAPACITY;
    unsigned address=(dw1>>17)&3u;
    if(address>=2)return BN_SFDP_ADDRESS_UNSUPPORTED;
    if(address==1)return BN_SFDP_ADDRESS_STATE_UNPROVEN;
    unsigned uniform=dw1&3u;
    if(uniform!=1u && uniform!=3u)return BN_SFDP_ERASE;
    if(uniform==1u && ((dw1>>8)&255u)!=0x20u)return BN_SFDP_ERASE;
    if(!t.sl && uniform!=1u)return BN_SFDP_TOPOLOGY;
    uint8_t mask=0,representative=0;
    for(unsigned i=0;i<4;++i){
        unsigned entry=(le32(c->bfpt+28u+(i/2u)*4u)>>((i%2u)*16u))&0xffffu;
        unsigned exponent=entry&255u,command=entry>>8;
        if(!exponent)continue;
        if(exponent>24u || command==0 || command==255u)return BN_SFDP_ERASE;
        if(command==0x20u && exponent!=12u)return BN_SFDP_ERASE;
        if(exponent==12u && command==0x20u){mask|=(uint8_t)(1u<<i);if(!representative)representative=(uint8_t)(i+1u);}
    }
    if(!mask)return BN_SFDP_ERASE;
    if(t.sl){result=static_map(c,mask);if(result!=BN_SFDP_OK)return result;}
    uint32_t erase_max=0,program_max=0,page=0;uint8_t fallback=0;
    bool puya_legacy=measured_puya_legacy(c,&t,jedec);
    if(t.bl>=40){
        uint32_t dw10=le32(c->bfpt+36),factor=2u*(1u+(dw10&15u));
        for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){
            unsigned field=(dw10>>(4u+i*7u))&127u;
            uint32_t unit=(field>>5)==0?1000u:(field>>5)==1?16000u:(field>>5)==2?128000u:1000000u;
            uint64_t maximum=(uint64_t)((field&31u)+1u)*unit*factor;
            if(maximum>BN_FLASH_OPERATION_BUDGET_US)return BN_SFDP_TIMING;
            if(maximum>erase_max)erase_max=(uint32_t)maximum;
        }
    }else{
        if(jedec==UINT32_C(0x204018)){erase_max=400000;fallback=1;}
        else if(puya_legacy){erase_max=240000;fallback=2;}
        else return BN_SFDP_TIMING_MISSING;
    }
    if(t.bl>=44){
        uint32_t dw11=le32(c->bfpt+40);
        unsigned exponent=(dw11>>4)&15u;
        if(exponent!=8u)return BN_SFDP_PAGE_SIZE;
        page=256;
        program_max=(1u+((dw11>>8)&31u))*(dw11&(1u<<13)?64u:8u)*2u*(1u+(dw11&15u));
        if(program_max>BN_FLASH_OPERATION_BUDGET_US)return BN_SFDP_TIMING;
    }else{
        if(jedec==UINT32_C(0x204018)){page=256;program_max=3000;fallback=1;}
        else if(puya_legacy){page=256;program_max=2400;fallback=2;}
        else return BN_SFDP_TIMING_MISSING;
    }
    if(t.bl>=56){
        /* Zephyr default polling is RDSR05/WIP0; alternative-only 70h cannot
         * be substituted into the existing RP2350 ROM polling loop. */
        unsigned polling=(le32(c->bfpt+52)>>2)&63u;
        if(polling && !(polling&1u))return BN_SFDP_POLLING;
    }
    out->capacity_bytes=UINT32_C(0x1000000);out->page_bytes=page;out->sector_bytes=4096;
    out->program_max_us=program_max;out->erase_max_us=erase_max;out->watchdog_us=BN_FLASH_WATCHDOG_US;
    out->erase_type=representative;out->address_bytes=3;out->used_historical_missing_fields=fallback;
    out->has_static_sector_map=t.sl?1u:0u;return BN_SFDP_OK;
}
