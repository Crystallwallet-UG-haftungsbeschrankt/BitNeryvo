#include "bw_firmware_check.h"
#include "sha2.h"
#include "memzero.h"
#include <stddef.h>
#include <string.h>
#if defined(BWT_NS_USB) && BWT_NS_USB
#include "ns_usb/ns_usb_abi.h"
#include "ns_usb_image.h"
#endif

#if defined(BWT_RAM_BOOT_CANDIDATE) && BWT_RAM_BOOT_CANDIDATE
#include "ns_usb/ram_candidate_image.h"
#include <arm_cmse.h>
extern uint8_t __ram_text_start__[], __ram_text_end__[], __bw_ram_ro_end[];
extern uint8_t __bw_ns_code_start[], __bw_ns_code_used_end[];
static uint8_t baseline[32];
static bool baseline_set;

bool bw_firmware_candidate_sources_ok(void) {
    uintptr_t begin=(uintptr_t)__ram_text_start__, end=(uintptr_t)__bw_ram_ro_end;
    uintptr_t ns=(uintptr_t)bw_ns_image, data=(uintptr_t)bw_ns_initial_data;
    return begin==UINT32_C(0x20000000) && end>begin && end<=UINT32_C(0x2003a000) &&
        (uintptr_t)__ram_text_end__>begin && (uintptr_t)__ram_text_end__<=end &&
        ns>=begin && ns<=end && BW_NS_CODE_SOURCE_SIZE<=end-ns &&
        data>=begin && data<=end && BW_NS_DATA_SOURCE_SIZE<=end-data &&
        cmse_TTA((void *)ns).flags.secure &&
        cmse_TTA((void *)(ns+BW_NS_CODE_SOURCE_SIZE-1u)).flags.secure &&
        cmse_TTA((void *)data).flags.secure &&
        cmse_TTA((void *)(data+BW_NS_DATA_SOURCE_SIZE-1u)).flags.secure &&
        (uintptr_t)__bw_ns_code_start==UINT32_C(0x20040000) &&
        (uintptr_t)__bw_ns_code_used_end>UINT32_C(0x20040000) &&
        (uintptr_t)__bw_ns_code_used_end<=UINT32_C(0x20041000);
}

static void candidate_measure(uint8_t hash[32]) {
    SHA256_CTX ctx;
    sha256_Init(&ctx);
    sha256_Update(&ctx,__ram_text_start__,(size_t)(__bw_ram_ro_end-__ram_text_start__));
    sha256_Update(&ctx,__bw_ns_code_start,4096u);
    sha256_Final(&ctx,hash);memzero(&ctx,sizeof ctx);
}

bool bw_firmware_candidate_prepare(void) {
    if(baseline_set || !bw_firmware_candidate_sources_ok())return false;
    /* Captured before the first NS execution, never accepted lazily later. */
    candidate_measure(baseline);baseline_set=true;return true;
}

bool bw_firmware_check_run(bw_fw_report *r) {
    static const char hex[]="0123456789abcdef";
    if(!r)return false;
    memset(r,0,sizeof *r);
    if(!baseline_set || !bw_firmware_candidate_sources_ok())return false;
    /* RAM corruption measurement relative to first invocation. ROM signature
     * authentication is a different gate: this baseline cannot authenticate
     * an unsigned replacement. Mutable .data/.bss and secrets are excluded. */
    uint8_t hash[32];
    r->bytes=(uint32_t)(__bw_ram_ro_end-__ram_text_start__)+4096u;
    candidate_measure(hash);
    for(size_t i=0;i<sizeof hash;++i) {
        r->hash_hex[2u*i]=hex[hash[i]>>4];r->hash_hex[2u*i+1u]=hex[hash[i]&15u];
    }
    r->text_matches=memcmp(hash,baseline,sizeof hash)==0;
    r->ns_matches=bw_ns_candidate_code_matches((const uint8_t *)BW_NS_CODE_START);
    r->passed=r->text_matches && r->ns_matches;
    memzero(hash,sizeof hash);
    return r->passed;
}
#else
extern uint8_t __flash_binary_start[], __flash_binary_end[];
extern uint8_t __ram_text_source__[], __ram_text_start__[], __ram_text_end__[];
extern uint8_t __bw_ns_code_start[], __bw_ns_code_source[];

bool bw_firmware_check_run(bw_fw_report *r) {
    static const char hex[] = "0123456789abcdef";
    if (!r) return false;
    memset(r, 0, sizeof *r);
    uintptr_t begin = (uintptr_t)__flash_binary_start;
    uintptr_t end = (uintptr_t)__flash_binary_end;
    uintptr_t text = (uintptr_t)__ram_text_start__;
    uintptr_t text_end = (uintptr_t)__ram_text_end__;
    uintptr_t source = (uintptr_t)__ram_text_source__;
    uintptr_t ns_source = (uintptr_t)__bw_ns_code_source;
    if (begin != UINT32_C(0x10000000) || end <= begin ||
        end > UINT32_C(0x10100000) || text < UINT32_C(0x20000000) ||
        text_end <= text || text_end > UINT32_C(0x2003e000) ||
        source < begin || source > end || text_end-text > end-source ||
        ns_source < begin || ns_source > end || end-ns_source < 4096u ||
        (uintptr_t)__bw_ns_code_start != UINT32_C(0x20040000)) return false;
    uint8_t hash[32];
    r->bytes = (uint32_t)(end-begin);
    sha256_Raw(__flash_binary_start, r->bytes, hash);
    for (size_t i=0; i<sizeof hash; ++i) {
        r->hash_hex[2u*i] = hex[hash[i] >> 4];
        r->hash_hex[2u*i+1u] = hex[hash[i] & 15u];
    }
    memzero(hash, sizeof hash);
    r->text_matches = memcmp(__ram_text_start__, __ram_text_source__, text_end-text)==0;
    r->ns_matches = memcmp(__bw_ns_code_start, __bw_ns_code_source, 4096u)==0;
#if defined(BWT_NS_USB) && BWT_NS_USB
    r->ns_matches = r->ns_matches &&
        memcmp((const void *)BW_NS_CODE_START,bw_ns_image,
               BW_NS_CODE_END-BW_NS_CODE_START)==0;
#endif
    r->passed = r->text_matches && r->ns_matches;
    return r->passed;
}

#endif
