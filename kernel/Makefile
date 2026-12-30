# ============================================
#  kernel/Makefile — Phase 2 build
#  make        -> build myos.bin
#  make run    -> build + boot in QEMU
#  make clean  -> remove build files
# ============================================

CC      = gcc
CFLAGS  = -m32 -ffreestanding -O2 -Wall -Wextra \
          -fno-pie -fno-pic -fno-stack-protector -fno-builtin
LDFLAGS = -m32 -no-pie -T linker.ld -nostdlib

ASM     = nasm
ASMFLAGS = -f elf32

OBJS = boot.o interrupts.o kernel.o memory.o

all: myos.bin

myos.bin: $(OBJS) linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.asm
	$(ASM) $(ASMFLAGS) $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: myos.bin
	qemu-system-i386 -kernel myos.bin

clean:
	rm -f $(OBJS) myos.bin

.PHONY: all run clean
