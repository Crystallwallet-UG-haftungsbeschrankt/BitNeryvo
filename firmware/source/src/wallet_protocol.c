/* Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
 * SPDX-License-Identifier: Apache-2.0 */
#include "wallet_protocol.h"
#include <string.h>

static const uint8_t info[] =
    "device=BitNeryvo\nprotocol=1\nnetwork=mainnet\nsigning=false\n"
    "max_payload=1024\ncommands=1,2,3,4\n";

static void wipe(void *p, size_t length) {
    volatile uint8_t *b = p;
    while (length--) *b++ = 0;
}
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void write32(uint8_t *p, uint32_t value) {
    for (unsigned i=0; i<4; ++i) p[i]=(uint8_t)(value >> (8u*i));
}
static bool disjoint(const void *a, size_t an, const void *b, size_t bn) {
    uintptr_t x=(uintptr_t)a, y=(uintptr_t)b;
    if (an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return false;
    return x+an<=y || y+bn<=x;
}
void bw_protocol_revoke(bw_protocol *p) {
    if (!p) return;
    wipe(p->account,sizeof p->account);
    p->account_length=0; p->approved_ms=0; p->state=BW_PROTOCOL_UNARMED;
}
void bw_protocol_close(bw_protocol *p) {
    if (p) wipe(p,sizeof *p);
}
bool bw_protocol_start(bw_protocol *p, uint32_t session_id, uint32_t now_ms) {
    if (!p) return false;
    bw_protocol_close(p);
    if (!session_id || session_id==UINT32_MAX) return false;
    p->session_id=session_id; p->started_ms=now_ms; p->open=true;
    return true;
}
void bw_protocol_tick(bw_protocol *p, uint32_t now_ms, bool gates_ok) {
    if (!p) return;
    if (!gates_ok) { bw_protocol_close(p); return; }
    if (!p->open) return;
    if ((uint32_t)(now_ms-p->started_ms)>=BW_PROTOCOL_SESSION_MS) {
        bw_protocol_close(p); p->state=BW_PROTOCOL_EXPIRED; return;
    }
    if (p->state==BW_PROTOCOL_ARMED &&
        (uint32_t)(now_ms-p->approved_ms)>=BW_PROTOCOL_APPROVAL_MS) {
        bw_protocol_revoke(p); p->state=BW_PROTOCOL_EXPIRED;
    }
}
/* Validate the exact public envelope, NOT derivation/checksum provenance.
 * That belongs to the trusted local exporter, never the protocol caller/host. */
static bool packet_valid(const uint8_t *packet, size_t length) {
    static const char *const fields[]={"FPR=","XPUB=","RECEIVE=","CHANGE="};
    static const size_t prefix_len[]={4,5,8,7};
    if (!packet || length<18u || length>BW_PROTOCOL_MAX_PAYLOAD ||
        memcmp(packet,"BWT-PUB-2\n",10)!=0) return false;
    for (size_t i=0; i<length; ++i)
        if (packet[i]!='\n' && (packet[i]<32u || packet[i]>126u)) return false;
    size_t pos=10;
    for (unsigned f=0; f<4; ++f) {
        size_t n=prefix_len[f];
        if (n>length-pos || memcmp(packet+pos,fields[f],n)!=0) return false;
        pos+=n;
        size_t start=pos;
        while (pos<length && packet[pos]!='\n') ++pos;
        if (pos==length || pos==start) return false;
        if (f==0) {
            if (pos-start!=8u) return false;
            for (size_t i=start; i<pos; ++i)
                if (!((packet[i]>='0' && packet[i]<='9') ||
                      (packet[i]>='a' && packet[i]<='f'))) return false;
        } else if (f==1) {
            if (pos-start<5u || memcmp(packet+start,"xpub",4)!=0) return false;
        } else {
            if (pos-start<7u || memcmp(packet+start,"wpkh([",6)!=0) return false;
        }
        ++pos;
    }
    return length-pos==4u && memcmp(packet+pos,"END\n",4)==0;
}
bool bw_protocol_local_approve(bw_protocol *p, const uint8_t *packet,
        size_t length, uint32_t now_ms, bool gates_ok) {
    if (!p) return false;
    bw_protocol_tick(p,now_ms,gates_ok);
    bool valid=p->open && packet && disjoint(p,sizeof *p,packet,length) &&
        packet_valid(packet,length);
    bw_protocol_revoke(p);
    if (!valid) return false;
    memcpy(p->account,packet,length); p->account_length=length;
    p->approved_ms=now_ms; p->state=BW_PROTOCOL_ARMED;
    return true;
}
size_t bw_protocol_handle(bw_protocol *p, const uint8_t *request, size_t length,
        uint8_t *response, size_t capacity, uint32_t now_ms, bool gates_ok) {
    /* No writes to an aliased context/request, even on error. These are local
     * API contract failures, never an opportunity to preserve an approval. */
    if (!p) return 0;
    if (!response || !request || !disjoint(p,sizeof *p,response,capacity) ||
        !disjoint(p,sizeof *p,request,length) ||
        !disjoint(request,length,response,capacity)) {
        bw_protocol_close(p); return 0;
    }
    if (capacity>BW_PROTOCOL_MAX_RESPONSE) capacity=BW_PROTOCOL_MAX_RESPONSE;
    wipe(response,capacity);
    bw_protocol_tick(p,now_ms,gates_ok);
    if (!p->open) return 0;
    if (length!=BW_PROTOCOL_HEADER_SIZE || capacity<BW_PROTOCOL_HEADER_SIZE ||
        memcmp(request,"BNV1",4)!=0 || request[4]!=1 || request[6]!=0 ||
        request[7]!=0 || request[16]!=0 || request[17]!=0 ||
        request[18]!=0 || request[19]!=0) {
        bw_protocol_close(p); return 0;
    }
    uint8_t op=request[5], status=BW_PROTOCOL_OK;
    uint32_t id=read32(request+8), session=read32(request+12);
    const uint8_t *payload=NULL;
    uint8_t state=0;
    size_t payload_length=0;
    bool release=false;
    if (!id || id==UINT32_MAX) status=BW_PROTOCOL_BAD_REQUEST;
    else if ((!p->established && (op!=BW_PROTOCOL_GET_INFO || session!=0)) ||
             (p->established && session!=p->session_id)) status=BW_PROTOCOL_BAD_SESSION;
    else if (id<=p->last_request_id) status=BW_PROTOCOL_REPLAY;
    else {
        p->last_request_id=id;
        p->established=true;
        switch (op) {
        case BW_PROTOCOL_GET_INFO:
            payload=info; payload_length=sizeof info-1u; break;
        case BW_PROTOCOL_GET_STATUS:
            state=(uint8_t)p->state; payload=&state; payload_length=1; break;
        case BW_PROTOCOL_GET_ACCOUNT:
            if (p->state!=BW_PROTOCOL_ARMED) status=BW_PROTOCOL_NOT_AUTHORIZED;
            else { payload=p->account; payload_length=p->account_length; release=true; }
            break;
        case BW_PROTOCOL_CANCEL:
            bw_protocol_revoke(p); break;
        default:
            status=BW_PROTOCOL_UNSUPPORTED; break;
        }
    }
    if (payload_length>BW_PROTOCOL_MAX_PAYLOAD ||
        payload_length>capacity-BW_PROTOCOL_HEADER_SIZE) {
        bw_protocol_close(p); return 0;
    }
    if (release) p->state=BW_PROTOCOL_CONSUMED;
    memcpy(response,"BNV1",4); response[4]=1; response[5]=op;
    response[6]=1; response[7]=status;
    write32(response+8,id); write32(response+12,p->session_id);
    response[16]=(uint8_t)payload_length; response[17]=(uint8_t)(payload_length>>8);
    if (payload_length) memcpy(response+BW_PROTOCOL_HEADER_SIZE,payload,payload_length);
    if (release) {
        wipe(p->account,sizeof p->account); p->account_length=0; p->approved_ms=0;
    }
    return BW_PROTOCOL_HEADER_SIZE+payload_length;
}
