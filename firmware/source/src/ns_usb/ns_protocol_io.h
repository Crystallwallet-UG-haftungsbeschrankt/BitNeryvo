#ifndef BW_NS_PROTOCOL_IO_H
#define BW_NS_PROTOCOL_IO_H
#include "ns_usb_abi.h"
#include <stdbool.h>
/* Nonsecure transport only: no parsing, grants, keys or Secure callbacks. */
void bw_ns_protocol_io_init(void);
void bw_ns_protocol_io_link_lost(void);
uint32_t bw_ns_protocol_io_poll(volatile bw_ns_protocol_mailbox *box, uint32_t now);
uint32_t bw_ns_protocol_io_send(volatile bw_ns_protocol_mailbox *box);
#endif
