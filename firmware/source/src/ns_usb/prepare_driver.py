"""Create an auditable narrow polling-only TinyUSB RP2350 port in build dir."""
import argparse,hashlib,json,pathlib
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('source',type=pathlib.Path)
parser.add_argument('dest',type=pathlib.Path)
parser.add_argument('--protocol',action='store_true',help='Bound EP0 abort/address completion for the isolated protocol image only')
args=parser.parse_args();source=args.source;dest=args.dest;dest.mkdir(parents=True,exist_ok=True)
changes={
 'rp2040_usb.c':[
  ('  reset_block(RESETS_RESET_USBCTRL_BITS);','  /* Secure controller owns peripheral reset. */'),
  ('  unreset_block_wait(RESETS_RESET_USBCTRL_BITS);','  /* Peripheral is already out of reset. */'),
  # Device EP0 has no endpoint-control register (NULL in dcd_rp2040.c).
  # Its SIE_CTRL_EP0_INT_1BUF policy uses only buffer0. Preserve the existing
  # nonzero-endpoint path; never access address zero to emulate a register.
  ('\n  uint32_t ep_ctrl = *ep->endpoint_control;',
   '\n  uint32_t ep_ctrl = ep->endpoint_control ? *ep->endpoint_control : 0u;'),
  ('  bool const force_single = (!is_host && !tu_edpt_dir(ep->ep_addr)) ||',
   '  bool const force_single = (ep->endpoint_control == NULL) || (!is_host && !tu_edpt_dir(ep->ep_addr)) ||'),
  ('  *ep->endpoint_control = ep_ctrl;',
   '  if (ep->endpoint_control) *ep->endpoint_control = ep_ctrl;'),
  ('  if ((*ep->endpoint_control) & EP_CTRL_DOUBLE_BUFFERED_BITS) {',
   '  if (ep->endpoint_control && ((*ep->endpoint_control) & EP_CTRL_DOUBLE_BUFFERED_BITS)) {')],
 'dcd_rp2040.c':[
  ('  irq_add_shared_handler(USBCTRL_IRQ, dcd_rp2040_irq, PICO_SHARED_IRQ_HANDLER_HIGHEST_ORDER_PRIORITY);','  /* Poll dcd_int_handler from NS step; no NVIC handler. */'),
  ('  irq_remove_handler(USBCTRL_IRQ, dcd_rp2040_irq);','  /* No NS NVIC handler was installed. */'),
  ('  irq_set_enabled(USBCTRL_IRQ, true);','  /* No IRQs: calls are serialized polling steps. */'),
  ('  irq_set_enabled(USBCTRL_IRQ, false);','  /* No IRQs: calls are serialized polling steps. */'),
  ('  reset_block(RESETS_RESET_USBCTRL_BITS);','  /* Secure controller owns peripheral reset. */'),
  ('  unreset_block_wait(RESETS_RESET_USBCTRL_BITS);','  /* Secure controller owns peripheral reset. */')]}
if args.protocol:
    # A failed hardware abort must not resume SETUP/transfer processing. This
    # fixed poll budget is not a replacement for the Secure 20ms watchdog.
    # The caller latches a public error, skips tud_task_ext, and resets USB.
    changes['dcd_rp2040.c'] += [
        ('#include "rp2040_usb.h"', '#include "rp2040_usb.h"\n\nextern void bw_ns_usb_driver_error(uint32_t reason);\nextern void bw_ns_usb_address_wait(bool pending);'),
        ('TU_ATTR_ALWAYS_INLINE static inline void reset_ep0(void) {',
         'TU_ATTR_ALWAYS_INLINE static inline bool reset_ep0(void) {'),
        ('        while ((usb_hw->abort_done & abort_mask) != abort_mask) {}',
         '        uint32_t abort_polls = 4096u;\n'
         '        while ((usb_hw->abort_done & abort_mask) != abort_mask) {\n'
         '          if (--abort_polls == 0u) {\n'
         '            bw_ns_usb_driver_error(1u); /* EP0_ABORT_TIMEOUT */\n'
         '            return false;\n'
         '          }\n'
         '        }'),
        ('    ep->next_pid = 1u;\n  }\n}',
         '    ep->next_pid = 1u;\n  }\n  return true;\n}'),
        ('    reset_ep0();', '    if (!reset_ep0()) return;'),
        # Keep the status ACK and subsequent address commit within one bounded
        # NS call. Returning to Secure/UI before this commit can miss USB's
        # 2ms SET_ADDRESS recovery interval. This hook never invokes tud_task.
        ('  hw_endpoint_xfer(0x80, NULL, 0);',
         '  bw_ns_usb_address_wait(true);\n  hw_endpoint_xfer(0x80, NULL, 0);'),
        ('    usb_hw->dev_addr_ctrl = (uint8_t) request->wValue;',
         '    usb_hw->dev_addr_ctrl = (uint8_t) request->wValue;\n'
         '    bw_ns_usb_address_wait(false);')]
report={}
for filename,replacements in changes.items():
    original=(source/filename).read_bytes();text=original.decode().replace('\r\n','\n')
    for old,new in replacements:
        if text.count(old)!=1:raise RuntimeError('Upstream drift: '+filename+' '+old)
        text=text.replace(old,new)
    (dest/filename).write_text(text,encoding='utf8')
    report[filename]={'source_sha256':hashlib.sha256(original).hexdigest(),
                      'ported_sha256':hashlib.sha256((dest/filename).read_bytes()).hexdigest(),
                      'exact_replacements':replacements}
(dest/'port-manifest.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
