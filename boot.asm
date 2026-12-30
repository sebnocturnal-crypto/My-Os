; ============================================
;  boot.asm — Phase 1: Bootloader Hello World
;  Built with NASM. Run: make run
;  What it does: BIOS loads this at 0x7C00,
;  we print a message using BIOS int 0x10,
;  then stop the CPU forever.
; ============================================

[BITS 16]
[ORG 0x7C00]

start:
    mov si, message        ; SI points to our text
    mov ah, 0x0E           ; BIOS teletype function

print_loop:
    lodsb                  ; load next char into AL, advance SI
    test al, al            ; is it the zero (end) byte?
    jz halt                ; yes -> stop
    int 0x10               ; print the character in AL
    jmp print_loop

halt:
    cli                    ; disable interrupts
    hlt                    ; stop CPU (saves power)
    jmp halt               ; just in case an interrupt wakes us

message db "MY OS IS BOOTING! Phase 1 complete - my own design comes next...", 0

; Pad the file to 510 bytes, then add the boot signature 0xAA55
times 510 - ($ - $$) db 0
dw 0xAA55
