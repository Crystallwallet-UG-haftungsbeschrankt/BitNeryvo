#ifndef BW_NS_USB_ABI_H
#define BW_NS_USB_ABI_H
#include <stdint.h>
#define BW_NS_CODE_START UINT32_C(0x20042000)
#define BW_NS_CODE_END UINT32_C(0x20052000)
#define BW_NS_DATA_START UINT32_C(0x20052000)
#define BW_NS_DATA_END UINT32_C(0x2005a000)
#define BW_NS_STACK_BOTTOM UINT32_C(0x2005a000)
#define BW_NS_STACK_TOP UINT32_C(0x2005c000)
#define BW_NS_USB_MAGIC UINT32_C(0x42574e53)
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#define BW_NS_USB_VERSION 3u
#elif defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#define BW_NS_USB_VERSION 2u
#else
#define BW_NS_USB_VERSION 1u
#endif
#define BW_NS_PACKET_MAX 2048u
enum {BW_NS_OP_BENIGN=0,BW_NS_OP_START=1,BW_NS_OP_POLL=2,
      BW_NS_OP_CANARY=3,BW_NS_OP_HANG=4,BW_NS_OP_USB_READ=5,BW_NS_OP_REPLY=6,
      BW_NS_OP_START_SIGN=7};
enum {BW_NS_RESULT_ERROR=0,BW_NS_RESULT_IDLE=1,BW_NS_RESULT_SENDING=2,
      BW_NS_RESULT_QUEUED=3,BW_NS_RESULT_REQUEST=4,BW_NS_RESULT_DISCONNECTED=5,
      BW_NS_RESULT_TRANSPORT_ERROR=6,BW_NS_RESULT_BENIGN=0x5a};
#define BW_NS_PROTOCOL_HEADER_SIZE 20u
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
#define BW_NS_PROTOCOL_REQUEST_SIZE 276u
#else
#define BW_NS_PROTOCOL_REQUEST_SIZE 20u
#endif
#define BW_NS_PROTOCOL_RESPONSE_MAX 1044u
typedef struct {
    uint32_t rx_length,tx_length,connected,reserved;
    uint8_t rx[BW_NS_PROTOCOL_REQUEST_SIZE];
    uint8_t tx[BW_NS_PROTOCOL_RESPONSE_MAX];
} bw_ns_protocol_mailbox;
typedef struct {
    uint32_t magic,version,entry,vector_table,data_start,data_end,stack_top,reserved;
} bw_ns_usb_api;
typedef struct {uint32_t length,generation;uint8_t data[BW_NS_PACKET_MAX];} bw_ns_usb_packet;
#endif
