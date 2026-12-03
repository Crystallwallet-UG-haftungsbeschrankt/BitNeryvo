#include "wallet_sign_transport.h"
#include "sha2.h"
#include <string.h>

static const uint8_t info[] =
    "device=BitNeryvo\nprotocol=2\nnetwork=mainnet\nsigning=true\n"
    "max_request_payload=256\nmax_response_payload=1024\n"
    "commands=1,2,4,16,17,18,19\n";

static void wipe(void *p, size_t n) {
    volatile uint8_t *b = p;
    while (n--) *b++ = 0;
}
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint16_t read16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static void write32(uint8_t *p, uint32_t value) {
    for (unsigned i=0; i<4; ++i) p[i]=(uint8_t)(value >> (8u*i));
}
static bool disjoint(const void *a, size_t an, const void *b, size_t bn) {
    uintptr_t x=(uintptr_t)a, y=(uintptr_t)b;
    if (an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return false;
    return x+an<=y || y+bn<=x;
}
static bool same32(const uint8_t a[32], const uint8_t b[32]) {
    uint8_t difference=0;
    for (unsigned i=0; i<32; ++i) difference|=(uint8_t)(a[i]^b[i]);
    return difference==0;
}
void bw_sign_close(bw_sign_transport *p) {
    if (p) wipe(p,sizeof *p);
}
void bw_sign_disconnect(bw_sign_transport *p) {
    if (!p) return;
    if (p->state!=BW_SIGN_COMMITTED && p->state!=BW_SIGN_RESULT) {
        bw_sign_close(p); return;
    }
    p->open=false; p->established=false;
    p->session_id=0; p->last_request_id=0; p->started_ms=0;
}
bool bw_sign_start(bw_sign_transport *p, uint32_t session_id, uint32_t now_ms,
                   enum bw_sign_mode mode) {
    if (!p) return false;
    if (!session_id || session_id==UINT32_MAX) {
        bw_sign_close(p); return false;
    }
    if (mode==BW_SIGN_MODE_UPLOAD) {
        bw_sign_close(p);
    } else if (mode!=BW_SIGN_MODE_RESULT || p->open || p->state!=BW_SIGN_RESULT) {
        bw_sign_close(p); return false;
    }
    p->session_id=session_id; p->started_ms=now_ms;
    p->last_request_id=0; p->established=false;
    p->mode=mode; p->open=true;
    return true;
}
void bw_sign_tick(bw_sign_transport *p, uint32_t now_ms) {
    if (p && p->open && (uint32_t)(now_ms-p->started_ms)>=BW_SIGN_SESSION_MS)
        bw_sign_close(p);
}
enum bw_sign_state bw_sign_get_state(const bw_sign_transport *p) {
    return p ? p->state : BW_SIGN_ERROR;
}
const uint8_t *bw_sign_committed_input(const bw_sign_transport *p, size_t *length) {
    if (length) *length=0;
    if (!p || !length || p->open || p->state!=BW_SIGN_COMMITTED || p->input_consumed ||
        p->buffer_length!=p->expected_length) return NULL;
    *length=p->buffer_length;
    return p->buffer;
}
bool bw_sign_consume_input(bw_sign_transport *p) {
    if (!p || p->state!=BW_SIGN_COMMITTED || p->input_consumed || p->open)
        return false;
    wipe(p->buffer,sizeof p->buffer);
    p->buffer_length=0; p->input_consumed=true;
    return true;
}
uint8_t *bw_sign_result_buffer(bw_sign_transport *p, size_t *capacity) {
    if (capacity) *capacity=0;
    if (!p || !capacity || p->state!=BW_SIGN_COMMITTED || !p->input_consumed ||
        p->open) return NULL;
    *capacity=sizeof p->buffer;
    return p->buffer;
}
bool bw_sign_publish_result(bw_sign_transport *p, size_t length,
                            const uint8_t original_sha256[32]) {
    if (!p || !original_sha256 || p->state!=BW_SIGN_COMMITTED ||
        !p->input_consumed || p->open || !length || length>sizeof p->buffer ||
        !disjoint(p,sizeof *p,original_sha256,32) ||
        !same32(p->expected_sha256,original_sha256)) {
        bw_sign_close(p); return false;
    }
    p->buffer_length=(uint32_t)length; p->read_offset=0; p->state=BW_SIGN_RESULT;
    return true;
}
size_t bw_sign_handle(bw_sign_transport *p, const uint8_t *request,
                      size_t request_length, uint8_t *response,
                      size_t response_capacity, uint32_t now_ms) {
    if (!p) return 0;
    if (!request || !response || !disjoint(p,sizeof *p,request,request_length) ||
        !disjoint(p,sizeof *p,response,response_capacity) ||
        !disjoint(request,request_length,response,response_capacity)) {
        bw_sign_close(p); return 0;
    }
    if (response_capacity>BW_SIGN_MAX_RESPONSE) response_capacity=BW_SIGN_MAX_RESPONSE;
    wipe(response,response_capacity);
    bw_sign_tick(p,now_ms);
    if (!p->open) return 0;
    if (request_length<BW_SIGN_HEADER_SIZE || request_length>BW_SIGN_MAX_REQUEST ||
        response_capacity<BW_SIGN_HEADER_SIZE ||
        memcmp(request,"BNV2",4)!=0 || request[4]!=2 || request[6]!=0 ||
        request[7]!=0 || request[18]!=0 || request[19]!=0 ||
        read16(request+16)>BW_SIGN_MAX_REQUEST_PAYLOAD ||
        request_length!=BW_SIGN_HEADER_SIZE+(size_t)read16(request+16)) {
        bw_sign_close(p); return 0;
    }
    uint8_t op=request[5], status=BW_SIGN_OK;
    uint32_t id=read32(request+8), session=read32(request+12);
    const uint8_t *data=request+BW_SIGN_HEADER_SIZE;
    size_t data_length=read16(request+16);
    uint8_t metadata[37]={0};
    const uint8_t *payload=NULL;
    size_t payload_length=0;
    bool final_read=false, cancel=false;
    if (!id || id==UINT32_MAX) status=BW_SIGN_BAD_REQUEST;
    else if ((!p->established && (op!=BW_SIGN_INFO || session!=0)) ||
             (p->established && (op==BW_SIGN_INFO || session!=p->session_id)))
        status=BW_SIGN_BAD_SESSION;
    else if (id<=p->last_request_id) status=BW_SIGN_REPLAY;
    else {
        p->last_request_id=id; p->established=true;
        switch (op) {
        case BW_SIGN_INFO:
            if (data_length) goto malformed;
            payload=info; payload_length=sizeof info-1u; break;
        case BW_SIGN_STATUS:
            if (data_length) goto malformed;
            metadata[0]=(uint8_t)p->state;
            if (p->state==BW_SIGN_COMMITTED || p->state==BW_SIGN_RESULT) {
                write32(metadata+1,p->buffer_length);
                memcpy(metadata+5,p->expected_sha256,32);
            }
            payload=metadata; payload_length=sizeof metadata; break;
        case BW_SIGN_CANCEL:
            if (data_length) goto malformed;
            cancel=true; break;
        case BW_SIGN_BEGIN:
            if (p->mode!=BW_SIGN_MODE_UPLOAD || p->state!=BW_SIGN_IDLE ||
                p->upload_used) { status=BW_SIGN_NOT_AUTHORIZED; break; }
            if (data_length!=36) goto malformed;
            p->expected_length=read32(data);
            if (!p->expected_length || p->expected_length>BW_SIGN_MAX_UPLOAD)
                goto malformed;
            memcpy(p->expected_sha256,data+4,32);
            p->buffer_length=0; p->upload_used=true; p->state=BW_SIGN_RECEIVING;
            break;
        case BW_SIGN_CHUNK:
            if (p->mode!=BW_SIGN_MODE_UPLOAD || p->state!=BW_SIGN_RECEIVING) {
                status=BW_SIGN_NOT_AUTHORIZED; break;
            }
            if (data_length<5 || read32(data)!=p->buffer_length ||
                data_length-4>p->expected_length-p->buffer_length)
                goto malformed;
            memcpy(p->buffer+p->buffer_length,data+4,data_length-4);
            p->buffer_length+=(uint32_t)(data_length-4);
            break;
        case BW_SIGN_COMMIT:
            if (p->mode!=BW_SIGN_MODE_UPLOAD || p->state!=BW_SIGN_RECEIVING) {
                status=BW_SIGN_NOT_AUTHORIZED; break;
            }
            if (data_length || p->buffer_length!=p->expected_length)
                goto malformed;
            { uint8_t digest[32];
              sha256_Raw(p->buffer,p->buffer_length,digest);
              bool valid=same32(digest,p->expected_sha256);
              wipe(digest,sizeof digest);
              if (!valid) goto malformed;
            }
            p->state=BW_SIGN_COMMITTED;
            break;
        case BW_SIGN_READ:
            if (p->mode!=BW_SIGN_MODE_RESULT || p->state!=BW_SIGN_RESULT) {
                status=BW_SIGN_NOT_AUTHORIZED; break;
            }
            if (data_length!=6 || read32(data)!=p->read_offset) goto malformed;
            { uint16_t requested=read16(data+4);
              if (!requested || requested>BW_SIGN_MAX_RESPONSE_PAYLOAD ||
                  p->read_offset>=p->buffer_length) goto malformed;
              payload_length=p->buffer_length-p->read_offset;
              if (payload_length>requested) payload_length=requested;
              payload=p->buffer+p->read_offset;
              final_read=p->read_offset+payload_length==p->buffer_length;
            }
            break;
        default:
            status=BW_SIGN_UNSUPPORTED; break;
        }
    }
    if (payload_length>BW_SIGN_MAX_RESPONSE_PAYLOAD ||
        payload_length>response_capacity-BW_SIGN_HEADER_SIZE) goto malformed;
    memcpy(response,"BNV2",4); response[4]=2; response[5]=op;
    response[6]=1; response[7]=status;
    write32(response+8,id); write32(response+12,p->session_id);
    response[16]=(uint8_t)payload_length;
    response[17]=(uint8_t)(payload_length>>8);
    if (payload_length) memcpy(response+BW_SIGN_HEADER_SIZE,payload,payload_length);
    if (op==BW_SIGN_READ && status==BW_SIGN_OK) {
        wipe(p->buffer+p->read_offset,payload_length);
        p->read_offset+=(uint32_t)payload_length;
        if (final_read) {
            wipe(p->buffer,sizeof p->buffer);
            wipe(p->expected_sha256,sizeof p->expected_sha256);
            p->expected_length=0; p->buffer_length=0; p->state=BW_SIGN_DONE;
        }
    }
    size_t result=BW_SIGN_HEADER_SIZE+payload_length;
    if (cancel) bw_sign_close(p);
    return result;
malformed:
    bw_sign_close(p); return 0;
}
