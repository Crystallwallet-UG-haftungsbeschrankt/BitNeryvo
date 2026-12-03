/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "../src/wallet_protocol.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Public envelope fixture. Zero is outside Base58, so this field cannot be a wallet key. */
#define TEST_FIELD "TestOnly0OnlyTest0"
#define XPUB "xpub" TEST_FIELD TEST_FIELD TEST_FIELD TEST_FIELD TEST_FIELD TEST_FIELD "END"
static const uint8_t packet[]="BWT-PUB-2\nFPR=73c5da0a\nXPUB=" XPUB
    "\nRECEIVE=wpkh([73c5da0a/84h/0h/0h]" XPUB "/0/*)#afwvtk2s"
    "\nCHANGE=wpkh([73c5da0a/84h/0h/0h]" XPUB "/1/*)#vatdkr6g\nEND\n";
static const char info[]="device=BitNeryvo\nprotocol=1\nnetwork=mainnet\nsigning=false\nmax_payload=1024\ncommands=1,2,3,4\n";
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL line %u: %s\n",(unsigned)__LINE__,#x); exit(1); } } while (0)
static void put32(uint8_t *p,uint32_t x) { for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(x>>(8u*i)); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static bool zero(const uint8_t *p,size_t n) { while(n--)if(*p++)return false;return true; }
static void request(uint8_t *q,uint8_t op,uint32_t id,uint32_t session) {
    memset(q,0,20);memcpy(q,"BNV1",4);q[4]=1;q[5]=op;put32(q+8,id);put32(q+12,session);
}
static size_t call(bw_protocol *p,uint8_t op,uint32_t id,uint32_t session,uint32_t now,uint8_t *r) {
    uint8_t q[20];request(q,op,id,session);memset(r,0xa5,BW_PROTOCOL_MAX_RESPONSE);
    return bw_protocol_handle(p,q,sizeof q,r,BW_PROTOCOL_MAX_RESPONSE,now,true);
}
static void response(const uint8_t *r,size_t n,uint8_t op,uint8_t status,uint32_t id,uint32_t session,size_t payload) {
    CHECK(n==20+payload);CHECK(memcmp(r,"BNV1",4)==0);CHECK(r[4]==1&&r[5]==op&&r[6]==1&&r[7]==status);
    CHECK(get32(r+8)==id&&get32(r+12)==session);CHECK((size_t)(r[16]|((unsigned)r[17]<<8))==payload);
    CHECK(r[18]==0&&r[19]==0);CHECK(zero(r+n,BW_PROTOCOL_MAX_RESPONSE-n));
}
static void begin(bw_protocol *p,uint32_t now) {
    uint8_t r[BW_PROTOCOL_MAX_RESPONSE];CHECK(bw_protocol_start(p,17,now));
    size_t n=call(p,1,1,0,now,r);response(r,n,1,0,1,17,sizeof info-1);CHECK(memcmp(r+20,info,sizeof info-1)==0);
}
static void approve(bw_protocol *p,uint32_t now) { CHECK(bw_protocol_local_approve(p,packet,sizeof packet-1,now,true));CHECK(p->state==BW_PROTOCOL_ARMED); }
static void session_flow(void) {
    bw_protocol p;uint8_t r[BW_PROTOCOL_MAX_RESPONSE];begin(&p,100);
    response(r,call(&p,3,2,17,101,r),3,1,2,17,0);CHECK(zero(p.account,sizeof p.account));
    response(r,call(&p,2,3,17,102,r),2,0,3,17,1);CHECK(r[20]==0);
    approve(&p,103);response(r,call(&p,1,4,17,104,r),1,0,4,17,sizeof info-1);
    response(r,call(&p,2,5,17,105,r),2,0,5,17,1);CHECK(r[20]==1);CHECK(p.approved_ms==103&&p.started_ms==100);
    response(r,call(&p,3,6,17,106,r),3,0,6,17,sizeof packet-1);CHECK(memcmp(r+20,packet,sizeof packet-1)==0);
    CHECK(p.state==BW_PROTOCOL_CONSUMED&&p.account_length==0&&zero(p.account,sizeof p.account));
    response(r,call(&p,3,6,17,107,r),3,4,6,17,0);
    response(r,call(&p,3,7,17,108,r),3,1,7,17,0);
    response(r,call(&p,2,8,17,109,r),2,0,8,17,1);CHECK(r[20]==2);
    approve(&p,110);response(r,call(&p,4,9,17,111,r),4,0,9,17,0);
    CHECK(p.state==0&&zero(p.account,sizeof p.account));response(r,call(&p,3,10,17,112,r),3,1,10,17,0);
    approve(&p,113);bw_protocol_revoke(&p);CHECK(p.open&&p.last_request_id==10&&zero(p.account,sizeof p.account));
    bw_protocol_close(&p);CHECK(!p.open&&zero((const uint8_t *)&p,sizeof p));
}
static void ids_and_sessions(void) {
    bw_protocol p;uint8_t r[BW_PROTOCOL_MAX_RESPONSE];begin(&p,0);approve(&p,0);
    response(r,call(&p,3,2,99,0,r),3,3,2,17,0);CHECK(p.last_request_id==1&&p.state==1);
    response(r,call(&p,1,2,0,0,r),1,3,2,17,0);CHECK(p.last_request_id==1);
    response(r,call(&p,3,0,17,0,r),3,2,0,17,0);
    response(r,call(&p,3,UINT32_MAX,17,0,r),3,2,UINT32_MAX,17,0);CHECK(p.last_request_id==1&&p.state==1);
    response(r,call(&p,99,2,17,0,r),99,5,2,17,0);CHECK(p.state==1);
    response(r,call(&p,4,1,17,0,r),4,4,1,17,0);CHECK(p.state==1);
    response(r,call(&p,2,UINT32_MAX-1,17,0,r),2,0,UINT32_MAX-1,17,1);
    response(r,call(&p,3,UINT32_MAX,17,0,r),3,2,UINT32_MAX,17,0);
    response(r,call(&p,3,1,17,0,r),3,4,1,17,0);CHECK(p.state==1);
    CHECK(bw_protocol_start(&p,18,10));CHECK(zero(p.account,sizeof p.account));
    response(r,call(&p,3,1,0,10,r),3,3,1,18,0);CHECK(!p.established);
    response(r,call(&p,1,1,18,10,r),1,3,1,18,0);CHECK(!p.established);
    response(r,call(&p,1,1,0,10,r),1,0,1,18,sizeof info-1);
    response(r,call(&p,3,2,17,10,r),3,3,2,18,0);
    CHECK(!bw_protocol_start(&p,0,0)&&!p.open);CHECK(!bw_protocol_start(&p,UINT32_MAX,0));
    CHECK(!bw_protocol_start(NULL,17,0));
}
static void malformed(void) {
    const unsigned offsets[]={0,1,2,3,4,6,7,16,17,18,19};
    bw_protocol p;uint8_t q[40],r[BW_PROTOCOL_MAX_RESPONSE];
    for(unsigned i=0;i<sizeof offsets/sizeof offsets[0];++i) {
        begin(&p,0);approve(&p,0);request(q,3,2,17);q[offsets[i]]^=0x80;
        memset(r,0xa5,sizeof r);CHECK(bw_protocol_handle(&p,q,20,r,sizeof r,0,true)==0);
        CHECK(!p.open&&zero(p.account,sizeof p.account)&&zero(r,sizeof r));
    }
    for(size_t n=0;n<=40;++n)if(n!=20) {
        begin(&p,0);approve(&p,0);request(q,3,2,17);request(q+20,3,3,17);
        CHECK(bw_protocol_handle(&p,q,n,r,sizeof r,0,true)==0);CHECK(!p.open&&zero(p.account,sizeof p.account));
    }
    /* Two complete commands must be dispatched separately, never one batch. */
    begin(&p,0);approve(&p,0);request(q,3,2,17);request(q+20,3,3,17);
    CHECK(bw_protocol_handle(&p,q,40,r,sizeof r,0,true)==0);CHECK(zero(r,sizeof r));
}
static void capacity_and_alias(void) {
    bw_protocol p;uint8_t q[20],r[BW_PROTOCOL_MAX_RESPONSE+1];request(q,3,2,17);
    for(size_t n=0;n<20+sizeof packet-1;++n) {
        begin(&p,0);approve(&p,0);memset(r,0xa5,sizeof r);
        CHECK(bw_protocol_handle(&p,q,20,r,n,0,true)==0);CHECK(!p.open&&zero(p.account,sizeof p.account));
        CHECK(zero(r,n));CHECK(r[n]==0xa5);
    }
    begin(&p,0);approve(&p,0);memset(r,0xa5,sizeof r);
    CHECK(bw_protocol_handle(&p,q,20,r,20+sizeof packet-1,0,true)==20+sizeof packet-1);
    CHECK(r[20+sizeof packet-1]==0xa5);
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_handle(&p,q,20,q,20,0,true)==0);CHECK(!p.open);
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_handle(&p,q,20,p.account,20,0,true)==0);CHECK(!p.open&&zero(p.account,sizeof p.account));
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_handle(&p,p.account,20,r,sizeof r,0,true)==0);CHECK(!p.open);
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_handle(&p,q,20,NULL,20,0,true)==0);CHECK(!p.open);
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_handle(&p,NULL,20,r,sizeof r,0,true)==0);CHECK(!p.open);
}
static void deadlines_and_gates(void) {
    bw_protocol p;uint8_t r[BW_PROTOCOL_MAX_RESPONSE];begin(&p,100);approve(&p,500);
    response(r,call(&p,2,2,17,60099,r),2,0,2,17,1);CHECK(r[20]==1);
    CHECK(call(&p,3,3,17,60100,r)==0);CHECK(!p.open&&p.state==3&&zero(p.account,sizeof p.account)&&zero(r,sizeof r));
    begin(&p,UINT32_MAX-100);approve(&p,UINT32_MAX-50);
    response(r,call(&p,3,2,17,49,r),3,0,2,17,sizeof packet-1);
    begin(&p,UINT32_MAX-100);approve(&p,UINT32_MAX-50);bw_protocol_tick(&p,59899,true);
    CHECK(!p.open&&p.state==3&&zero(p.account,sizeof p.account));
    begin(&p,100);approve(&p,100);bw_protocol_tick(&p,99,true);CHECK(!p.open);
    begin(&p,0);approve(&p,0);bw_protocol_tick(&p,1,false);CHECK(!p.open&&zero(p.account,sizeof p.account));
    begin(&p,0);approve(&p,0);CHECK(!bw_protocol_local_approve(&p,packet,sizeof packet-1,1,false));CHECK(!p.open);
    begin(&p,0);approve(&p,0);uint8_t q[20];request(q,3,2,17);
    CHECK(bw_protocol_handle(&p,q,20,r,sizeof r,1,false)==0);CHECK(!p.open&&zero(r,sizeof r));
    begin(&p,0);approve(&p,0);CHECK(bw_protocol_start(&p,18,1));CHECK(zero(p.account,sizeof p.account)&&p.state==0);
    /* Approval before host handshake is allowed, but not an unhandshaken read. */
    CHECK(bw_protocol_start(&p,19,0));approve(&p,0);response(r,call(&p,3,1,0,0,r),3,3,1,19,0);
    response(r,call(&p,1,1,0,0,r),1,0,1,19,sizeof info-1);response(r,call(&p,3,2,19,0,r),3,0,2,19,sizeof packet-1);
}
static void local_packet_validation(void) {
    bw_protocol p;uint8_t bad[BW_PROTOCOL_MAX_PAYLOAD+1];
    for(size_t n=0;n<sizeof packet-1;++n) {
        begin(&p,0);approve(&p,0);CHECK(!bw_protocol_local_approve(&p,packet,n,0,true));
        CHECK(p.state==0&&zero(p.account,sizeof p.account));
    }
    for(size_t i=0;i<sizeof packet-1;++i) {
        begin(&p,0);approve(&p,0);memcpy(bad,packet,sizeof packet-1);bad[i]=0;
        CHECK(!bw_protocol_local_approve(&p,bad,sizeof packet-1,0,true));CHECK(zero(p.account,sizeof p.account));
    }
    begin(&p,0);approve(&p,0);CHECK(!bw_protocol_local_approve(&p,NULL,100,0,true));
    begin(&p,0);approve(&p,0);CHECK(!bw_protocol_local_approve(&p,packet,BW_PROTOCOL_MAX_PAYLOAD+1,0,true));
    begin(&p,0);approve(&p,0);CHECK(!bw_protocol_local_approve(&p,p.account,p.account_length,0,true));CHECK(zero(p.account,sizeof p.account));
    begin(&p,0);memcpy(bad,packet,sizeof packet-1);bad[31]='x';CHECK(!bw_protocol_local_approve(&p,bad,sizeof packet-1,0,true));
    begin(&p,0);memcpy(bad,packet,sizeof packet-1);bad[8]='1';CHECK(!bw_protocol_local_approve(&p,bad,sizeof packet-1,0,true));
    /* Max bounded envelope: synthetic ASCII padding in a descriptor, not a
     * semantic derivation fixture. Provenance remains the Secure adapter's job. */
    size_t extra=BW_PROTOCOL_MAX_PAYLOAD-(sizeof packet-1), at=sizeof packet-6;
    memcpy(bad,packet,at);memset(bad+at,'A',extra);memcpy(bad+at+extra,packet+at,sizeof packet-1-at);
    begin(&p,0);CHECK(bw_protocol_local_approve(&p,bad,BW_PROTOCOL_MAX_PAYLOAD,0,true));
    uint8_t r[BW_PROTOCOL_MAX_RESPONSE];response(r,call(&p,3,2,17,0,r),3,0,2,17,BW_PROTOCOL_MAX_PAYLOAD);
    CHECK(memcmp(r+20,bad,BW_PROTOCOL_MAX_PAYLOAD)==0&&zero(p.account,sizeof p.account));
}
int main(void) {
    session_flow();ids_and_sessions();malformed();capacity_and_alias();deadlines_and_gates();local_packet_validation();
    printf("PASS: %u protocol checks; public synthetic data only\n",checks);return 0;
}
