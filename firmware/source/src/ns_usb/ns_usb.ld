ENTRY(bw_ns_entry)
MEMORY {
    CODE(rx) : ORIGIN = 0x20042000, LENGTH = 0x10000
    MAILBOX(rw) : ORIGIN = 0x20052000, LENGTH = 0x1000
    DATA(rw) : ORIGIN = 0x20053000, LENGTH = 0x7000
    STACK(rw) : ORIGIN = 0x2005a000, LENGTH = 0x2000
}
SECTIONS {
    .text : {
        KEEP(*(.ns_api))
        . = ALIGN(256);
        KEEP(*(.ns_vectors))
        *(.text*) *(.rodata*)
        . = ALIGN(4);
        __code_end = .;
    } > CODE
    .mailbox (NOLOAD) : {KEEP(*(.ns_mailbox))} > MAILBOX
    .data : {*(.data*)} > DATA
    .bss (NOLOAD) : {*(.bss*) *(COMMON) . = ALIGN(4);__bss_end = .;} > DATA
    .stack (NOLOAD) : {. += LENGTH(STACK);} > STACK
    /DISCARD/ : {*(.ARM.exidx*) *(.ARM.extab*) *(.eh_frame*)}
}
/* The Secure loader copies the complete flat image including initialized
 * TinyUSB data. No NS CRT or second copy table runs. */
ASSERT(SIZEOF(.data) <= 0x7000, "NS initialized data exceeds budget")
ASSERT(__code_end <= 0x20052000, "NS code exceeds budget")
ASSERT(__bss_end <= 0x2005a000, "NS data exceeds budget")
ASSERT(SIZEOF(.mailbox) <= 0x1000, "NS packet exceeds mailbox")
