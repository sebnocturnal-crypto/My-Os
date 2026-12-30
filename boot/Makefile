# ============================================
#  boot/Makefile — Phase 1 build
#  make        -> build boot.img (floppy image)
#  make run    -> build + boot in QEMU
#  make clean  -> remove build files
# ============================================

ASM = nasm

all: boot.img

boot.img: boot.asm
	$(ASM) -f bin boot.asm -o boot.img

run: boot.img
	qemu-system-i386 -fda boot.img

clean:
	rm -f boot.img

.PHONY: all run clean
