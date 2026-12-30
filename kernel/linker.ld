/* Linker script for the Phase 2 kernel.
   Tells the linker where everything goes in memory.
   The kernel is loaded at 1 MB (0x100000) — the classic
   spot, safely above the BIOS/bootloader area. */

ENTRY(_start)

SECTIONS
{
    . = 0x100000;

    .text BLOCK(4K) : ALIGN(4K)
    {
        *(.multiboot)      /* must be near the start of the file */
        *(.text)
    }

    .rodata BLOCK(4K) : ALIGN(4K)
    {
        *(.rodata)
    }

    .data BLOCK(4K) : ALIGN(4K)
    {
        *(.data)
    }

    .bss BLOCK(4K) : ALIGN(4K)
    {
        *(COMMON)
        *(.bss)
    }
}
