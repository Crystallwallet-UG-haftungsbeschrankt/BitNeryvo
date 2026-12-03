/* SDK no_flash leaves VTOR on the image's immutable vector table. Install
 * a separate Secure table at the normal early runtime-init point, before
 * alarm/IRQ registration; the original remains covered by the RAM baseline. */
#include <stdint.h>
#include <string.h>
#include "pico.h"
#include "pico/runtime_init.h"
#include "hardware/irq.h"
#include "hardware/structs/scb.h"
#include "wallet_platform.h"

#if !BWT_RAM_BOOT_CANDIDATE || !PICO_NO_FLASH || !PICO_RUNTIME_NO_INIT_INSTALL_RAM_VECTOR_TABLE
#error "Candidate runtime vector override only"
#endif
static uint32_t vectors[VTABLE_FIRST_IRQ+PICO_NUM_VTABLE_IRQS] __attribute__((aligned(512)));
extern const uint32_t __vectors[], __vectors_end[];
extern uint8_t __bw_secure_state_start[], __bw_secure_state_end[];
extern uint8_t __bw_transport_start[], __bw_transport_end[];
extern uint8_t __bw_psbt_input_start[], __bw_psbt_input_end[];
void runtime_init_install_ram_vector_table(void) {
    /* The linker moves only these mutable BSS objects to an otherwise unused
     * Secure window. SDK BSS clearing covers RAM, so clear this NOLOAD region
     * explicitly at the same early runtime stage on every reset, including
     * watchdog and ROM chain-image entry. Never retain credentials across boot. */
    memset(__bw_secure_state_start,0,
        (size_t)(__bw_secure_state_end-__bw_secure_state_start));
    /* The signing USB transport is NOLOAD in its own Secure-only range.
     * Scrub it on warm and cold entry before any peripheral or session starts. */
    memset(__bw_transport_start,0,(size_t)(__bw_transport_end-__bw_transport_start));
    /* The PSBT copy has the same reset lifetime as the parser BSS. Clear its
     * separate Secure NOLOAD storage before any application/NS execution. */
    memset(__bw_psbt_input_start,0,(size_t)(__bw_psbt_input_end-__bw_psbt_input_start));
    uint32_t words=((uintptr_t)__vectors_end-(uintptr_t)__vectors)/sizeof(uint32_t);
    uint32_t count=sizeof vectors/sizeof vectors[0];
    if(words>count)words=count;
    memcpy(vectors,__vectors,words*sizeof(uint32_t));
    for(uint32_t i=words;i<count;++i)vectors[i]=(uintptr_t)__unhandled_user_irq;
    scb_hw->vtor=(uintptr_t)vectors;
    __asm volatile("dsb sy\nisb sy":::"memory");
}
/* SDK NO_INIT deliberately omits both definition and declaration. Register
 * our override in this translation unit at the identical 10080 priority. */
PICO_RUNTIME_INIT_FUNC_RUNTIME(runtime_init_install_ram_vector_table, PICO_RUNTIME_INIT_INSTALL_RAM_VECTOR_TABLE);
bool bw_wallet_candidate_vectors_ok(void) {
    /* Reset, NMI and fault entries are never replaced by this application.
     * SDK-managed external IRQs retain their normal registration behaviour.
     * Compare volatile live entries against the boot-measured image. */
    const volatile uint32_t *live=vectors;
    return scb_hw->vtor==(uintptr_t)vectors &&
        (uintptr_t)vectors>=UINT32_C(0x20000000) &&
        (uintptr_t)vectors+sizeof vectors<=UINT32_C(0x2003a000) &&
        live[0]==__vectors[0] && live[1]==__vectors[1] &&
        live[2]==__vectors[2] && live[3]==__vectors[3] &&
        live[4]==__vectors[4] && live[5]==__vectors[5] &&
        live[6]==__vectors[6] && live[7]==__vectors[7];
}
