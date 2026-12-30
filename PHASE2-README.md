# Phase 2 — Your First Kernel in C ✅

This is the big jump: your OS stops being 512 bytes of assembly and becomes a
real C program. It boots, prints colored text straight to screen memory,
handles hardware interrupts, reads your keyboard, and runs a tiny shell.

## What's in `kernel/`

| File | What it does |
| --- | --- |
| `boot.asm` | Multiboot entry point. QEMU loads the kernel here, CPU is already in 32-bit mode, sets up a stack, calls `kernel_main` in C. |
| `kernel.c` | The whole kernel: VGA text printing, GDT, PIC remap, IDT, PS/2 keyboard driver, shell, IRQ handler. |
| `interrupts.asm` | One tiny stub per interrupt (0–47). Saves registers, calls the C handler, restores, returns. |
| `linker.ld` | Tells the linker to place the kernel at 1 MB in memory. |
| `Makefile` | Builds `myos.bin` and boots it in QEMU. |

Your Phase 1 `boot/` folder is untouched — that's your trophy. Phase 2 lives
in its own folder.

## How to run it

**1. Install the tools** (Ubuntu/Debian):

```bash
sudo apt update
sudo apt install nasm qemu-system-x86 make gcc gdb git
```

**2. Build and boot:**

```bash
cd kernel
make run
```

You should see:

```
MY OS - Phase 2 kernel in C
VGA text mode, GDT, IDT and keyboard are live.
Type 'help' and press Enter.

myos>
```

**3. Try it out** — type these commands and press Enter:

- `help` — list commands
- `echo hello from my os` — prints your text back
- `about` — info about the kernel
- `clear` — wipes the screen

Backspace works. Shift works (try `echo HELLO`). The screen scrolls when
you fill it.

## The Phase 2 checkpoint ✅

- [ ] Kernel boots and prints the banner in green
- [ ] You can type letters and they appear (keyboard driver works)
- [ ] `help`, `echo`, `clear`, `about` all work
- [ ] Backspace deletes, Shift capitalizes
- [ ] Screen scrolls instead of crashing at the bottom

When all five are true, commit it:

```bash
git add kernel/
git commit -m "Phase 2: C kernel with VGA text, GDT, IDT, keyboard, shell"
git push
```

## How it works (the 5 ideas)

1. **VGA text mode** — the screen is 80×25 cells at memory address `0xB8000`.
   Each cell is 2 bytes: a character + a color. Writing to that address
   *is* drawing on the screen. No BIOS involved anymore.
2. **GDT** — the Global Descriptor Table tells the CPU what memory segments
   exist. We install 3: null, code (`0x08`), data (`0x10`), then reload the
   segment registers.
3. **IDT** — the Interrupt Descriptor Table maps each interrupt number to a
   handler function. `interrupts.asm` provides the stubs; `kernel.c` wires
   them up.
4. **PIC remap** — hardware interrupts (keyboard, timer) normally arrive as
   vectors 0–15, colliding with CPU exceptions. We remap them to 32–47.
5. **PS/2 keyboard** — the keyboard sends scancodes (key numbers) to port
   `0x60`. We translate them to ASCII with a lookup table, handle Shift and
   Backspace, and feed characters to the shell.

## If it crashes

- **Black screen / triple fault reboot** — you changed something in the GDT,
  IDT, or stack. Note what you changed last; that's the bug 90% of the time.
- **Red "CPU EXCEPTION" message** — an interrupt fired that the CPU itself
  raised (e.g. divide by zero, page fault). The message tells you it happened;
  the cause is in whatever code ran just before.
- **Keyboard types garbage** — check the scancode table in `kernel.c`
  (section 6) against the OSDev Wiki "PS/2 Keyboard" page.
- **QEMU says "no bootable device"** — you ran `make run` in the wrong
  folder. It must be `kernel/`, not `boot/`.

## What's next

**Phase 3 — Memory.** Paging (virtual memory) and a heap allocator
(`kmalloc`). That's where your OS learns to hand out RAM on demand instead
of using fixed addresses. Read the OSDev Wiki "Paging" page when you're
ready — and don't skip ahead to the GUI. Your design comes in Phase 6, on
top of a kernel that can handle memory, tasks, and files first.
