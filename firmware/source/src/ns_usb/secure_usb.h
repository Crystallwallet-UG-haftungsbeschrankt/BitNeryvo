#ifndef BW_SECURE_USB_H
#define BW_SECURE_USB_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Secure core0, privileged Thread mode only, serialized with the wallet/UI.
 * The caller consumes a LOCAL approval ticket before begin. Only public ASCII
 * is accepted; this low-level transport cannot authenticate semantic provenance.
 * No Secure USB stack, Non-secure gateway, callback or private pointer exists.
 */
#define BW_USB_PUBLIC_MAX 1024u
enum bw_usb_status {BW_USB_OFF=0, BW_USB_WAITING, BW_USB_SENDING,
                   BW_USB_QUEUED, BW_USB_FAILED};
/* Local diagnostics only: never an authorization input or an NS ABI.
 * IRQ bits mean observed, not an exact event count. connected_seen is an
 * untrusted NS report. VBUS is overridden by the driver, not cable evidence. */
typedef struct bw_ns_usb_snapshot {
    uint32_t started, main_ctrl, muxing, pwr, sie_ctrl;
    uint32_t ints_seen, sie_status, dev_addr, polls, last_result;
    uint32_t connected_seen, end_reason;
} bw_ns_usb_snapshot;
enum bw_ns_usb_end_reason {
    BW_NS_USB_END_NONE=0, BW_NS_USB_END_LOCAL=1, BW_NS_USB_END_DEADLINE=2,
    BW_NS_USB_END_DISCONNECT=3, BW_NS_USB_END_TRANSPORT=4,
    BW_NS_USB_END_PROTOCOL=5, BW_NS_USB_END_REQUEST=6,
    BW_NS_USB_END_REPLY=7, BW_NS_USB_END_FAULT=8
};
/* Secure core0/UI only. Copies retained RAM; no MMIO or NS call. The first
 * end reason and last samples survive cleanup until the next accepted start. */
void bw_ns_usb_snapshot_read(bw_ns_usb_snapshot *out);
bool bw_ns_usb_prepare(void); /* Called by the TZ variant before SAU activation. */
bool bw_ns_usb_begin(const uint8_t *public_packet, size_t length);
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
/* Secure UI opens the public-only connection on its export confirmation page.
 * Approval is separate and takes ONLY the consumed local session export. */
bool bw_ns_usb_protocol_begin(void);
bool bw_ns_usb_protocol_approve(const uint8_t *public_packet,size_t length);
unsigned bw_ns_usb_protocol_state(void);
/* Strong application hook: current unlocked export page/session/storage.
 * No NS calls. Missing application support must fail closed. */
bool bw_export_usb_gate(void);
#endif
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
/* Secure application only. Upload bytes survive ONLY a normal post-COMMIT
 * disconnect. Parsing and private operations require USB fully reset. */
bool bw_ns_usb_sign_begin(bool result_mode);
unsigned bw_ns_usb_sign_state(void);
const uint8_t *bw_ns_usb_sign_input(size_t *length);
bool bw_ns_usb_sign_consume(void);
uint8_t *bw_ns_usb_sign_result(size_t *capacity);
bool bw_ns_usb_sign_publish(size_t length,const uint8_t original_sha256[32]);
/* Strong application hook, no NS calls: live unlocked session/page/storage. */
bool bw_signing_usb_gate(void);
#endif
enum bw_usb_status bw_ns_usb_poll(void);
void bw_ns_usb_cancel(void);
bool bw_ns_usb_boundary_ok(void);
bool bw_ns_usb_active(void);
void bw_ns_usb_emergency_stop(void); /* Fault context, reset only; never calls NS. */
void bw_ns_usb_test_hang(void); /* Explicit local test; must fault/halt. */
void bw_ns_usb_test_framebuffer(void); /* Explicit local test; must fault/halt. */
extern volatile uint32_t bw_ns_usb_diagnostic;
/* Last public execution stage only; no payload, key, pointer or register dump.
 * Emergency stop deliberately preserves it. Zero means no marked export yet.
 * Main owns 01=take export, 02=hash public export, 03=call begin.
 * Begin: 10=context, 11=pointer/format, 12=ASCII, 13=Secure SRAM range,
 * 14=readbacks/reload, 15=mailbox, 16=benign, 17=unreset/wait,
 * 18=activate/deadline, 19=MAIN_CTRL, 1a=NS USB read, 1b=NS start, 1f=ready.
 * Poll: 20=active/deadline, 21=invoke, 22=result, 2f=complete.
 * Invoke: 0x100 | (internal ABI op << 4) | phase. op: 0=benign, 1=start,
 * 2=poll, 3=canary, 4=hang, 5=USB read. phase: 0=context/readback gates,
 * 1=NS stack/context setup, 2=entry/deadline, 3=arm timer, 4=NS call,
 * 5=returned/deadline check, 6=cancel timer, 7=restore probe stack,
 * 8=post-call readbacks, 9=complete. These writes do not authorize anything. */
extern volatile uint32_t bw_ns_usb_stage;
extern volatile bool bw_ns_usb_timeout_observed;
/* False-return diagnostics, distinct from fatal-call 0x710x codes:
 * 710d USB MAIN_CTRL not at reset value; 710e actual NS MMIO read mismatch.
 * 7301 prepare context/reuse; 7302 reset; 7303 ABI; 7304 copy; 7305 alarm claim.
 * 7401 unprepared; 741x IRQ state (bit0 alarm disabled, bit1 priority nonzero,
 * bit2 USB IRQ enabled, bit3 PRIS absent); 742x USB reset state (bit0 reset
 * asserted, bit1 reset_done asserted, bit2 export active).
 */

#endif
