#include "ns_protocol_io.h"
#include "tusb.h"
#include <string.h>

static uint32_t used, sent, length, partial_since;
static bool ever_connected, lost, awaiting, transmitting;

void bw_ns_protocol_io_init(void) {
    used=sent=length=partial_since=0;
    ever_connected=lost=awaiting=transmitting=false;
}
void bw_ns_protocol_io_link_lost(void) {
    if(ever_connected)lost=true;
}
uint32_t bw_ns_protocol_io_send(volatile bw_ns_protocol_mailbox *box) {
    if(!awaiting || transmitting || !box->tx_length ||
       box->tx_length>BW_NS_PROTOCOL_RESPONSE_MAX)return BW_NS_RESULT_ERROR;
    length=box->tx_length;sent=0;transmitting=true;awaiting=false;
    return BW_NS_RESULT_IDLE;
}
uint32_t bw_ns_protocol_io_poll(volatile bw_ns_protocol_mailbox *box,uint32_t now) {
    bool connected=tud_cdc_connected();
    if(ever_connected && !connected)lost=true;
    box->connected=connected?1u:0u;
    if(lost)return BW_NS_RESULT_DISCONNECTED;
    if(!connected)return BW_NS_RESULT_IDLE;
    ever_connected=true;
    if(transmitting) {
        uint32_t count=length-sent,available=tud_cdc_write_available();
        if(count>available)count=available;
        if(count>64u)count=64u;
        if(count) {
            uint32_t written=tud_cdc_write((const void *)(box->tx+sent),count);
            if(written>count)return BW_NS_RESULT_ERROR;
            sent+=written;
        }
        (void)tud_cdc_write_flush();
        if(sent==length) {
            transmitting=false;box->tx_length=0;
            /* FIFO owns its copy. Do not retain an application reply cache. */
            memset((void *)box->tx,0,sizeof box->tx);
        }
        return BW_NS_RESULT_SENDING;
    }
    if(awaiting)return BW_NS_RESULT_REQUEST;
    if(used && (uint32_t)(now-partial_since)>=2000u)
        return BW_NS_RESULT_TRANSPORT_ERROR;
    uint32_t wanted=BW_NS_PROTOCOL_HEADER_SIZE;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(used>=BW_NS_PROTOCOL_HEADER_SIZE) {
        uint32_t payload=(uint32_t)box->rx[16]|((uint32_t)box->rx[17]<<8);
        if(payload>BW_NS_PROTOCOL_REQUEST_SIZE-BW_NS_PROTOCOL_HEADER_SIZE)
            return BW_NS_RESULT_TRANSPORT_ERROR;
        wanted+=payload;
    }
#endif
    uint8_t piece[BW_NS_PROTOCOL_REQUEST_SIZE];
    uint32_t count=tud_cdc_read(piece,wanted-used);
    if(count>wanted-used)return BW_NS_RESULT_ERROR;
    if(count) {
        if(!used)partial_since=now;
        memcpy((void *)(box->rx+used),piece,count);used+=count;
    }
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
    if(used>=BW_NS_PROTOCOL_HEADER_SIZE) {
        uint32_t payload=(uint32_t)box->rx[16]|((uint32_t)box->rx[17]<<8);
        if(payload>BW_NS_PROTOCOL_REQUEST_SIZE-BW_NS_PROTOCOL_HEADER_SIZE)
            return BW_NS_RESULT_TRANSPORT_ERROR;
        wanted=BW_NS_PROTOCOL_HEADER_SIZE+payload;
    }
#endif
    if(used==wanted) {
        box->rx_length=used;used=0;awaiting=true;
        return BW_NS_RESULT_REQUEST;
    }
    return BW_NS_RESULT_IDLE;
}
