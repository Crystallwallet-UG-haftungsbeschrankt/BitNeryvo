/* Reversible ROM-loaded SRAM candidate, NOT OTP provisioning.
 * Before SDK packaging all file-backed sections have VMA=LMA. SDK may
 * squash LMAs and describe ROM copies with LOAD_MAP; never a runtime copy. */
RAM_ORIGIN = 0x20000000;
RAM_LENGTH = 0x0003a000;
SCRATCH_X_ORIGIN = 0x2003a000;
SCRATCH_X_LENGTH = 0x00002000;
SCRATCH_Y_ORIGIN = 0x2003c000;
SCRATCH_Y_LENGTH = 0x00004000;
MEMORY
{
    NS_CODE(rx) : ORIGIN = 0x20040000, LENGTH = 0x1000
    NS_STACK(rw) : ORIGIN = 0x20041000, LENGTH = 0x1000
    SECURE_UI(rw) : ORIGIN = 0x2005c000, LENGTH = 0x21000
    SECURE_TRANSPORT(rw) : ORIGIN = 0x2007d000, LENGTH = 0x5000
}
INCLUDE "memmap_no_flash.incl"
ASSERT(__HeapLimit - __end__ >= 0x2000, "Less than 8 KiB Secure reserve")
ASSERT(__StackTop == 0x20040000, "Secure stack crosses NS boundary")
ASSERT(__StackTop - __StackBottom >= 0x4000, "Less than 16 KiB Secure stack")
ASSERT(__HeapLimit <= 0x2003a000, "Secure heap overlaps stack reservation")
ASSERT(SIZEOF(.stack1_dummy) == 0, "Secure state requires unused Core1 stack")
ASSERT(__StackBottom == 0x2003c000, "Core0 stack boundary changed")
ASSERT(__scratch_x_start__ == __scratch_x_end__, "Unexpected scratch-X payload")
__ram_text_start__ = ADDR(.text);
__ram_text_end__ = ADDR(.text) + SIZEOF(.text);
__bw_ram_ro_end = ADDR(.rodata) + SIZEOF(.rodata);
ASSERT(LOADADDR(.text) == ADDR(.text), "Text not ROM-loaded directly")
ASSERT(LOADADDR(.rodata) == ADDR(.rodata), "Constants not ROM-loaded directly")
ASSERT(LOADADDR(.data) == ADDR(.data), "Data not ROM-loaded directly")
ASSERT(bw_ns_image >= ADDR(.rodata) && bw_ns_image < __bw_ram_ro_end, "NS source outside Secure RAM constants")
