#include "ns_usb_abi.h"
#include "tusb.h"
#include "device/dcd.h"
#include "hardware/structs/usb.h"
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
#include "ns_protocol_io.h"
#endif
#if defined(__ARM_FEATURE_CMSE) && __ARM_FEATURE_CMSE == 3
#error "NS service must be compiled without -mcmse"
#endif
static uint32_t clock_ms;
static bool started;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
static bool signing_mode;
#endif
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
__attribute__((section(".ns_mailbox"))) volatile bw_ns_protocol_mailbox bw_ns_protocol_packet;
static uint32_t driver_error;
static bool address_pending;
/* Iteration budget, not a wall-clock guarantee. The independent Secure 20ms
 * deadline remains authoritative, including under hostile peripheral events. */
#define ADDRESS_POLL_LIMIT 4096u
void bw_ns_usb_driver_error(uint32_t reason) {if(!driver_error)driver_error=reason;}
void bw_ns_usb_address_wait(bool pending) {address_pending=pending;}
void tud_event_hook_cb(uint8_t rhport,uint32_t eventid,bool in_isr) {
    (void)rhport;(void)in_isr;
    /* An interrupted address transaction must not commit an old queued ACK
     * against a new SETUP or reset. The caller checks this latch before task
     * dispatch; it resets the transport instead of reporting completion. */
    if(address_pending && (eventid==DCD_EVENT_SETUP_RECEIVED ||
       eventid==DCD_EVENT_BUS_RESET || eventid==DCD_EVENT_UNPLUGGED ||
       eventid==DCD_EVENT_SUSPEND))bw_ns_usb_driver_error(3u);
    if(eventid==DCD_EVENT_BUS_RESET || eventid==DCD_EVENT_UNPLUGGED ||
       eventid==DCD_EVENT_SUSPEND)bw_ns_protocol_io_link_lost();
}
void tud_cdc_line_state_cb(uint8_t itf,bool dtr,bool rts) {
    (void)itf;(void)rts;
    if(!dtr)bw_ns_protocol_io_link_lost();
}
#else
static uint32_t sent;
__attribute__((section(".ns_mailbox"))) volatile bw_ns_usb_packet bw_ns_packet;
#endif
static void __attribute__((noreturn)) ns_halt(void) {for(;;)__asm volatile("nop");}
uint32_t bw_ns_entry(uint32_t op,uint32_t argument);
/* No NS exception is enabled. Any unexpected NS exception spins until the
 * Secure timer aborts the call; no SVC or privileged NS kernel is exposed. */
__attribute__((section(".ns_vectors"),used)) const uintptr_t bw_ns_vectors[16]={
    BW_NS_STACK_TOP,(uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,
    (uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,
    (uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,
    (uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt,(uintptr_t)ns_halt};
__attribute__((section(".ns_api"),used)) const bw_ns_usb_api bw_ns_api={
    BW_NS_USB_MAGIC,BW_NS_USB_VERSION,(uint32_t)(uintptr_t)bw_ns_entry,
    (uint32_t)(uintptr_t)bw_ns_vectors,BW_NS_DATA_START,BW_NS_DATA_END,BW_NS_STACK_TOP,0u};
uint32_t tusb_time_millis_api(void) {return clock_ms;}
void __attribute__((noreturn)) panic(const char *fmt,...) {(void)fmt;ns_halt();}
void __attribute__((noreturn)) hard_assertion_failure(void) {ns_halt();}
void __attribute__((noreturn)) __assert_func(const char *file,int line,const char *func,const char *expr) {
    (void)file;(void)line;(void)func;(void)expr;ns_halt();
}
/* TinyUSB's error/debug paths must never pull a host UART or Secure SDK. */
int printf(const char *fmt,...) {(void)fmt;return 0;}
void *memcpy(void *d,const void *s,size_t n) {uint8_t *a=d;const uint8_t *b=s;for(size_t i=0;i<n;++i)a[i]=b[i];return d;}
void *memset(void *d,int c,size_t n) {uint8_t *a=d;for(size_t i=0;i<n;++i)a[i]=(uint8_t)c;return d;}
void *memmove(void *d,const void *s,size_t n) {uint8_t *a=d;const uint8_t *b=s;if(a<b)for(size_t i=0;i<n;++i)a[i]=b[i];else while(n){--n;a[n]=b[n];}return d;}
int memcmp(const void *a,const void *b,size_t n) {const uint8_t *x=a,*y=b;for(size_t i=0;i<n;++i)if(x[i]!=y[i])return x[i]<y[i]?-1:1;return 0;}
size_t strlen(const char *s) {size_t n=0;while(s[n])++n;return n;}

uint32_t bw_ns_entry(uint32_t op,uint32_t argument) {
    clock_ms=argument;
    if(op==BW_NS_OP_BENIGN)return BW_NS_RESULT_BENIGN;
    /* Fixed, read-only MMIO probe. No address or expected value is supplied
     * by Secure. Controller is out of reset, still disabled/PHY isolated;
     * the Secure caller compares this real NS load before starting TinyUSB. */
    if(op==BW_NS_OP_USB_READ)return usb_hw->main_ctrl;
    if(op==BW_NS_OP_CANARY)return *(volatile const uint32_t *)(uintptr_t)argument;
    if(op==BW_NS_OP_HANG) {
        /* Adversarial developer test: NS masks must not block the priority-0
         * Secure deadline (AIRCR.PRIS=1, BFHFNMINS=0). */
        __asm volatile("cpsid if" ::: "memory");
        ns_halt();
    }
#if !defined(BWT_NATIVE_PROTOCOL) || !BWT_NATIVE_PROTOCOL
    uint32_t length=bw_ns_packet.length;
    if(!length || length>BW_NS_PACKET_MAX)return BW_NS_RESULT_ERROR;
#endif
    if(op==BW_NS_OP_START
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
       || op==BW_NS_OP_START_SIGN
#endif
       ) {
        if(started)return BW_NS_RESULT_ERROR;
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        signing_mode=op==BW_NS_OP_START_SIGN;
#endif
        const tusb_rhport_init_t init={.role=TUSB_ROLE_DEVICE,.speed=TUSB_SPEED_FULL};
        if(!tusb_rhport_init(0,&init))return BW_NS_RESULT_ERROR;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
        bw_ns_protocol_io_init();
        driver_error=0;
        address_pending=false;
#else
        sent=0;
#endif
        started=true;
        return BW_NS_RESULT_IDLE;
    }
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    if(op==BW_NS_OP_REPLY && started)return bw_ns_protocol_io_send(&bw_ns_protocol_packet);
#endif
    if(op!=BW_NS_OP_POLL || !started)return BW_NS_RESULT_ERROR;
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    /* SET_ADDRESS alone needs continuous service through its status ACK.
     * Pump from here, never recursively from a TinyUSB callback. The budget
     * covers the whole call and cannot be renewed by further host requests. */
    if(driver_error)return BW_NS_RESULT_TRANSPORT_ERROR;
    uint32_t address_polls=ADDRESS_POLL_LIMIT;
    do {
        dcd_int_handler(0); /* Never enable NS NVIC IRQ. */
        if(driver_error)return BW_NS_RESULT_TRANSPORT_ERROR;
        tud_task_ext(0,false);
        if(driver_error)return BW_NS_RESULT_TRANSPORT_ERROR;
        if(!address_pending)break;
        if(--address_polls==0u) {
            bw_ns_usb_driver_error(2u); /* SET_ADDRESS_STATUS_TIMEOUT */
            return BW_NS_RESULT_TRANSPORT_ERROR;
        }
    } while(address_pending);
    return bw_ns_protocol_io_poll(&bw_ns_protocol_packet,clock_ms);
#else
    dcd_int_handler(0); /* Poll peripheral events, never enable NS NVIC IRQ. */
    tud_task_ext(0,false);
    /* Ignore and drain application RX. Enumeration/control remains hostile
     * input to this entire NS image; no Secure gateway exists. */
    uint8_t discard[64];
    (void)tud_cdc_read(discard,sizeof discard);
    if(!tud_cdc_connected())return BW_NS_RESULT_IDLE;
    if(sent<length) {
        uint32_t available=tud_cdc_write_available();
        uint32_t count=length-sent;
        if(count>available)count=available;
        if(count>64u)count=64u;
        if(count)sent+=tud_cdc_write((const void *)(bw_ns_packet.data+sent),count);
    }
    (void)tud_cdc_write_flush();
    return sent==length?BW_NS_RESULT_QUEUED:BW_NS_RESULT_SENDING;
#endif
}

static const tusb_desc_device_t device_descriptor={
    .bLength=sizeof(tusb_desc_device_t),.bDescriptorType=TUSB_DESC_DEVICE,.bcdUSB=0x0200,
    .bDeviceClass=TUSB_CLASS_MISC,.bDeviceSubClass=MISC_SUBCLASS_COMMON,
    .bDeviceProtocol=MISC_PROTOCOL_IAD,.bMaxPacketSize0=64,
    .idVendor=0xcafe,.idProduct=0x4010,.bcdDevice=0x0001,
    .iManufacturer=1,.iProduct=2,.iSerialNumber=3,.bNumConfigurations=1};
uint8_t const *tud_descriptor_device_cb(void){return (const uint8_t *)&device_descriptor;}
#define CONFIG_LEN (TUD_CONFIG_DESC_LEN+TUD_CDC_DESC_LEN)
static const uint8_t config_descriptor[]={
    TUD_CONFIG_DESCRIPTOR(1,2,0,CONFIG_LEN,0,100),
    TUD_CDC_DESCRIPTOR(0,4,0x81,8,0x02,0x82,64)};
uint8_t const *tud_descriptor_configuration_cb(uint8_t index){return index==0?config_descriptor:NULL;}
uint16_t const *tud_descriptor_string_cb(uint8_t index,uint16_t language) {
    (void)language;static uint16_t out[48];
#if defined(BWT_NATIVE_PROTOCOL) && BWT_NATIVE_PROTOCOL
    static const char *const strings[]={"","BitNeryvo DEV","BitNeryvo Protocol v1","BNV-PROTO-01","Public account protocol"};
#else
    static const char *const strings[]={"","BitNeryvo DEV","Mainnet Public Export","BWT-NS-PUBLIC-01","Public descriptors"};
#endif
    size_t n=0;
    if(index==0){out[1]=0x0409;n=1;}
    else {if(index>=sizeof strings/sizeof strings[0])return NULL;const char *s=strings[index];
#if defined(BWT_PSBT_SIGNING) && BWT_PSBT_SIGNING
        if(signing_mode && index==2u)s="BitNeryvo Mainnet PSBT";
        if(signing_mode && index==3u)s="BNV-SIGN-01";
        if(signing_mode && index==4u)s="Locally approved mainnet signing";
#endif
        while(s[n] && n<47u){out[n+1u]=(uint8_t)s[n];++n;}}
    out[0]=(uint16_t)((TUSB_DESC_STRING<<8)|(2u*n+2u));return out;
}
