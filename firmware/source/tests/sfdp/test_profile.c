/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/bn_flash_profile.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "puya_fixture.h"

static uint8_t device[8192];
static unsigned checks,reads,commands;
static int fail_read;
static bool command_ok=true;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %u\n",(unsigned)__LINE__);return 1;}}while(0)
static void put32(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static void header(uint8_t *p,unsigned id,unsigned words,uint32_t address,unsigned minor){
    p[0]=(uint8_t)id;p[1]=(uint8_t)minor;p[2]=1;p[3]=(uint8_t)words;
    p[4]=(uint8_t)address;p[5]=(uint8_t)(address>>8);p[6]=(uint8_t)(address>>16);p[7]=(uint8_t)(id>>8);
}
/* Field-valid synthetic fixture, not a purported chip dump. Deliberately put
 * BFPT beyond512, because SFDP table pointers are not normal flash addresses. */
static void fixture(unsigned words){
    memset(device,0,sizeof device);reads=commands=0;fail_read=0;command_ok=true;
    memcpy(device,"SFDP",4);device[4]=6;device[5]=1;device[6]=0;device[7]=255;
    header(device+8,0xff00,words,1024,words>9?5:0);
    put32(device+1024,0x00002001); /* 3-only, uniform4K, opcode20 */
    put32(device+1028,0x07ffffff); /* 128Mbit */
    put32(device+1052,0xd810200c); /* ET1=4K20, ET2=64Kd8 */
    if(words>=10)put32(device+1060,0x00000221); /* (2+1)*16ms *4=192ms */
    if(words>=11)put32(device+1064,0x00000b80); /* page256, (11+1)*8us*2=192us */
}
static void smpt(unsigned regions){
    device[6]=1;header(device+16,0xff81,regions+1,2048,0);
    put32(device+2048,((regions-1)<<16)|3u);
    for(unsigned i=0;i<regions;++i)put32(device+2052+4*i,(((0x1000000u/regions)/256u-1u)<<8)|1u);
}
static bool read_bytes(void *context,uint32_t address,uint8_t *out,size_t len){
    (void)context;++reads;
    if((fail_read>0 && reads==(unsigned)fail_read) || len>128 || address>sizeof device || len>sizeof device-address)return false;
    memcpy(out,device+address,len);return true;
}
void flash_do_cmd(const uint8_t *tx,uint8_t *rx,size_t length){
    ++commands;
    if(length<6 || length>133 || tx[0]!=0x5a || tx[4]!=0){command_ok=false;return;}
    for(size_t i=5;i<length;++i)if(tx[i])command_ok=false;
    uint32_t address=((uint32_t)tx[1]<<16)|((uint32_t)tx[2]<<8)|tx[3];
    if(address>sizeof device || length-5>sizeof device-address){command_ok=false;return;}
    memset(rx,0,length);memcpy(rx+5,device+address,length-5);
}
static bool empty(const void *p,size_t n){const uint8_t *b=(const uint8_t*)p;while(n--)if(*b++)return false;return true;}
static int fails(bn_sfdp_capture *c,uint32_t id,bn_sfdp_status expected){
    bn_flash_profile p;memset(&p,0xa5,sizeof p);
    CHECK(bn_sfdp_validate(c,id,&p)==expected);CHECK(empty(&p,sizeof p));return 0;
}

int main(void){
    bn_sfdp_capture c,base;bn_flash_profile p;
    fixture(11);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);CHECK(reads==3);
    base=c;
    const uint32_t ids[]={0x123456,0xef4018,0x852018,0x204018,0xc84018};
    for(unsigned i=0;i<sizeof ids/sizeof ids[0];++i){
        CHECK(bn_sfdp_validate(&c,ids[i],&p)==BN_SFDP_OK);
        CHECK(p.capacity_bytes==0x1000000 && p.page_bytes==256 && p.sector_bytes==4096);
        CHECK(p.erase_max_us==192000 && p.program_max_us==192 && p.address_bytes==3);
        CHECK(!p.used_historical_missing_fields && p.watchdog_us==2000000);
    }
    put32(c.bfpt+4,0x8000001b);CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK);
    const uint32_t densities[]={0x03ffffff,0x0fffffff,0x80000020,0xffffffff,0};
    for(unsigned i=0;i<sizeof densities/sizeof densities[0];++i){c=base;put32(c.bfpt+4,densities[i]);CHECK(fails(&c,0x123456,BN_SFDP_CAPACITY)==0);}
    c=base;put32(c.bfpt,0x00022001);CHECK(fails(&c,0x123456,BN_SFDP_ADDRESS_STATE_UNPROVEN)==0);
    c=base;put32(c.bfpt,0x00042001);CHECK(fails(&c,0x123456,BN_SFDP_ADDRESS_UNSUPPORTED)==0);
    c=base;put32(c.bfpt,0x00062001);CHECK(fails(&c,0x123456,BN_SFDP_ADDRESS_UNSUPPORTED)==0);
    c=base;put32(c.bfpt+40,0xb90);CHECK(fails(&c,0x204018,BN_SFDP_PAGE_SIZE)==0);
    c=base;put32(c.bfpt+28,0xd810210c);CHECK(fails(&c,0x123456,BN_SFDP_ERASE)==0);
    c=base;put32(c.bfpt+28,0xd8102010);CHECK(fails(&c,0x123456,BN_SFDP_ERASE)==0);
    c=base;put32(c.bfpt,0x00002101);CHECK(fails(&c,0x123456,BN_SFDP_ERASE)==0);
    c=base;put32(c.bfpt,0x00002003);CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0);
    c=base;put32(c.bfpt+36,0xffffffff);CHECK(fails(&c,0x204018,BN_SFDP_TIMING)==0);
    c=base;c.bfpt_bytes=40;CHECK(fails(&c,0x123456,BN_SFDP_BOUNDS)==0);
    c=base;c.header[0]=0;CHECK(fails(&c,0x123456,BN_SFDP_HEADER)==0);
    c=base;c.parameter_headers[1]=0;CHECK(fails(&c,0x123456,BN_SFDP_PARAMETER)==0);

    fixture(9);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    CHECK(bn_sfdp_validate(&c,0x204018,&p)==BN_SFDP_OK);
    CHECK(p.used_historical_missing_fields && p.erase_max_us==400000 && p.program_max_us==3000);
    CHECK(fails(&c,0x852018,BN_SFDP_TIMING_MISSING)==0);
    CHECK(fails(&c,0x123456,BN_SFDP_TIMING_MISSING)==0);
    put32(c.bfpt+4,0x03ffffff);CHECK(fails(&c,0x204018,BN_SFDP_CAPACITY)==0);
    fixture(10);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    CHECK(bn_sfdp_validate(&c,0x204018,&p)==BN_SFDP_OK);
    CHECK(p.used_historical_missing_fields && p.erase_max_us==192000 && p.program_max_us==3000);
    put32(c.bfpt+36,0xffffffff);CHECK(fails(&c,0x204018,BN_SFDP_TIMING)==0);

    fixture(9);memcpy(device,puya_directory,sizeof puya_directory);
    memcpy(device+48,puya_bfpt,sizeof puya_bfpt);
    CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    CHECK(bn_sfdp_validate(&c,0x852018,&p)==BN_SFDP_OK);
    CHECK(p.used_historical_missing_fields==2 && p.page_bytes==256 && p.erase_max_us==240000 && p.program_max_us==2400);
    CHECK(fails(&c,0x123456,BN_SFDP_TIMING_MISSING)==0);
    c.bfpt[8]^=1;CHECK(fails(&c,0x852018,BN_SFDP_TIMING_MISSING)==0);
    c.bfpt[8]^=1;put32(c.bfpt+4,0x03ffffff);CHECK(fails(&c,0x852018,BN_SFDP_CAPACITY)==0);

    fixture(16);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK);
    put32(c.bfpt+52,8);CHECK(fails(&c,0x123456,BN_SFDP_POLLING)==0); /* 70-only */
    put32(c.bfpt+52,12);CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK); /* both */
    for(unsigned regions=1;regions<=16;regions*=2){
        fixture(11);smpt(regions);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
        CHECK(reads==4);CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK);CHECK(p.has_static_sector_map);
        c.smpt[4]&=0xfeu;CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0);
    }
    fixture(11);smpt(2);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    c.smpt[0]=0;CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0); /* dynamic detection */
    c.smpt[0]=2;CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0); /* not final */
    c.smpt[0]=3;c.smpt[1]=1;CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0); /* map ID */
    c.smpt[1]=0;put32(c.smpt+4,1);CHECK(fails(&c,0x123456,BN_SFDP_TOPOLOGY)==0); /* 256-byte overlay */
    fixture(11);smpt(1);put32(device+1024,0x2003);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_OK);
    CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK); /* static map proves20 throughout */

    for(int fail=1;fail<=4;++fail){fixture(11);smpt(1);fail_read=fail;CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_IO);CHECK(reads==(unsigned)fail);}
    fixture(11);device[6]=16;CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_BOUNDS);CHECK(reads==1);
    fixture(11);device[12]=1;CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_BOUNDS);CHECK(reads==2);
    fixture(11);device[12]=0xfc;device[13]=255;device[14]=255;CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_BOUNDS);
    fixture(11);device[6]=1;header(device+16,0xff00,11,2048,5);CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_PARAMETER);
    fixture(11);smpt(1);device[20]=0;device[21]=4;CHECK(bn_sfdp_collect(read_bytes,NULL,&c)==BN_SFDP_BOUNDS); /* overlap */

    fixture(11);smpt(2);CHECK(bn_sfdp_collect(bn_sfdp_rp2350_read,NULL,&c)==BN_SFDP_OK);
    CHECK(commands==4 && command_ok);CHECK(bn_sfdp_validate(&c,0x123456,&p)==BN_SFDP_OK);
    unsigned previous=commands;uint8_t temp[129];
    CHECK(!bn_sfdp_rp2350_read(NULL,0,temp,129));CHECK(!bn_sfdp_rp2350_read(NULL,0xffffff,temp,2));
    CHECK(!bn_sfdp_rp2350_read(NULL,0,NULL,1));CHECK(!bn_sfdp_rp2350_read((void*)device,0,temp,1));
    CHECK(commands==previous);
    /* Deterministic malformed captures exercise every byte/count under ASan.
     * Success is allowed when only irrelevant advertised capabilities changed. */
    uint32_t random=0x28413675;
    for(unsigned n=0;n<10000;++n){
        c=base;
        for(unsigned j=0;j<4;++j){random^=random<<13;random^=random>>17;random^=random<<5;((uint8_t*)&c)[random%sizeof c]^=(uint8_t)(random>>16);}
        bn_sfdp_status status=bn_sfdp_validate(&c,0x123456,&p);
        if(status==BN_SFDP_OK){CHECK(p.capacity_bytes==0x1000000 && p.page_bytes==256 && p.address_bytes==3 && p.sector_bytes==4096);CHECK(p.erase_max_us<=1900000 && p.program_max_us<=1900000);}
        else CHECK(empty(&p,sizeof p));
    }
    printf("PASS %u profile/transport checks; synthetic SFDP and mocked 5A only\n",checks);
    return 0;
}
