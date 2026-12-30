; ============================================
;  kernel/boot.asm — Phase 2: Multiboot entry
;  QEMU loads this kernel directly (-kernel).
;  The CPU is already in 32-bit protected mode,
;  so we just set up a stack and call C code.
;  (Your Phase 1 boot/boot.asm stays as-is —
;   this file is the kernel's own entry point.)
; ============================================

BITS 32

; --- Multiboot header (tells the bootloader how to load us) ---
section .multiboot
align 4
    dd 0x1BADB002              ; magic number
    dd 0x00                    ; flags (no special features)
    dd -(0x1BADB002 + 0x00)    ; checksum

; --- Entry point ---
section .text
global _start
extern kernel_main

_start:
    mov esp, stack_top         ; set up the stack
    call kernel_main           ; jump into C — never returns

hang:
    cli                        ; disable interrupts
    hlt                        ; stop the CPU
    jmp hang                   ; just in case

; --- Stack (16 KB, grows down from stack_top) ---
section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
