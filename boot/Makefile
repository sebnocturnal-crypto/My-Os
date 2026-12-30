# Phase 1 Makefile — builds & runs your bootloader in QEMU
# Install tools first (Ubuntu/Debian):
#   sudo apt install nasm qemu-system-x86

all: boot.bin

boot.bin: boot.asm
	nasm -f bin boot.asm -o boot.bin

run: boot.bin
	qemu-system-i386 -drive format=raw,file=boot.bin,if=floppy

clean:
	rm -f boot.bin
