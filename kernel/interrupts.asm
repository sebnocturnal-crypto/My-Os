; ============================================
;  kernel/interrupts.asm — ISR stubs
;  One tiny stub per interrupt vector (0..47).
;  Each stub pushes the interrupt number and
;  jumps to the common handler written in C.
;  Some CPU exceptions push an error code,
;  others don't — the macros handle both.
; ============================================

BITS 32

extern irq_handler

; --- Stub for interrupts that do NOT push an error code ---
%macro ISR_NOERR 1
global isr%1
isr%1:
    push 0              ; dummy error code (keeps stack layout uniform)
    push %1             ; interrupt number
    jmp isr_common_stub
%endmacro

; --- Stub for interrupts that DO push an error code ---
%macro ISR_ERR 1
global isr%1
isr%1:
    push %1             ; error code already pushed by the CPU
    jmp isr_common_stub
%endmacro

; CPU exceptions 0..31
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_NOERR 21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_NOERR 29
ISR_NOERR 30
ISR_NOERR 31

; Hardware IRQs 0..15 -> vectors 32..47
ISR_NOERR 32
ISR_NOERR 33
ISR_NOERR 34
ISR_NOERR 35
ISR_NOERR 36
ISR_NOERR 37
ISR_NOERR 38
ISR_NOERR 39
ISR_NOERR 40
ISR_NOERR 41
ISR_NOERR 42
ISR_NOERR 43
ISR_NOERR 44
ISR_NOERR 45
ISR_NOERR 46
ISR_NOERR 47

; Safe default for vectors 48..255 (never normally used)
global isr_default
isr_default:
    push 0
    push 255
    jmp isr_common_stub

; --- Common stub: save everything, call C, restore, return ---
isr_common_stub:
    pusha                       ; save all general registers
    mov ax, ds
    push eax                    ; save data segment (32-bit push keeps struct regs aligned)
    mov ax, 0x10                ; kernel data segment (from our GDT)
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    push esp                    ; pointer to saved registers -> C
    call irq_handler
    pop esp
    pop eax                     ; restore data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    popa                        ; restore general registers
    add esp, 8                  ; clean up error code + int number
    iret                        ; return from interrupt
