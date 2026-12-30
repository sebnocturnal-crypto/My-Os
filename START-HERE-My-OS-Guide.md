# START HERE — Build Your Own OS From Scratch (With Your Own Design)

**Your plan, based on what you picked:**
- Experience: Beginner
- Type: Build from absolute zero (your own kernel)
- Design: Totally unique / weird — not a Windows or macOS clone
- Goal: Personal OS you boot and use yourself

> Linux is not just an OS. Linux = a **kernel** (the core) + programs/tools + a **desktop design** (GNOME/KDE) + a distro that bundles it all.
> You will build all of those layers yourself, in order. Pretty design comes LAST, on top of a working kernel — that's how real OSs are made.

---

## 1. What an OS actually is (the layers)

```
┌─────────────────────────────────────────────┐
│  YOUR APPS: Shell, Calculator, Paint, Notes │  <- you design these
├─────────────────────────────────────────────┤
│  YOUR DESIGN: Windows, Dock, Icons, Colors  │  <- 100% YOURS ⭐
├─────────────────────────────────────────────┤
│  USERSPACE / LIBRARIES                      │
├─────────────────────────────────────────────┤
│  KERNEL: Memory, Tasks, Files, Drivers      │  <- the brain
├─────────────────────────────────────────────┤
│  BOOTLOADER: Starts the kernel when PC on   │
├─────────────────────────────────────────────┤
│  HARDWARE: CPU, RAM, Screen, Keyboard       │
└─────────────────────────────────────────────┘
```

Nothing works if the bottom layers don't work. That's why we build bottom-up.

---

## 2. Everything you need — checklist

### A. Computer & tools (free)
- [ ] A computer to develop on — **Linux is strongly recommended** (Ubuntu/Debian/Fedora). On Windows use WSL2 for learning C, but QEMU testing is easiest on real Linux or a Linux VM.
- [ ] A spare USB stick (2GB+) later for testing on a real PC. **Start only in a simulator (QEMU)** — it's safe and can't break your PC.
- [ ] GitHub account (save every version)

### B. Software to install
Install on Ubuntu/Debian:
```bash
sudo apt update
sudo apt install nasm qemu-system-x86 make gcc gdb git
```

| Tool | Why you need it |
|---|---|
| **A cross-compiler** (`i686-elf-gcc`) | Normal gcc makes programs for Linux/Windows. For your OS you need one that makes *bare-metal* code. You'll build this in Phase 0. |
| **NASM** | Assembler for the bootloader (tiny first code) |
| **QEMU** | Virtual PC to test your OS safely — no risk to your real computer |
| **Make** | Builds your OS with one command |
| **GDB** | Debugger when it crashes (it will crash. A lot. That's normal.) |
| **VS Code** | Editor |

### C. Languages (in this order — don't skip)
1. **C** — the main language of kernels. Learn: variables, arrays, `struct`, **pointers**, functions, bit operations (`& | << >>`). This is 80% of OS dev.
2. **x86 Assembly (just basics)** — registers, stack, `mov/int/jmp`. Only enough to boot and talk to hardware.
3. **Linux terminal commands** — `ls cd mkdir cp gcc make qemu-system-i386 ...`
4. Later (optional): C++ for apps, Python scripts for your build tools.

### D. Design tools (for YOUR look)
- Paper + pencil first (sketch screens)
- **Figma or Penpot** (free) — draw your desktop, windows, dock, icons
- **Krita / GIMP / Inkscape** — draw your logo and icons
- A color palette picker (e.g. Coolors)
- Later in code: you draw pixels yourself — rectangles, circles, "blobs" — with a graphics library *you* write. No ready-made UI toolkit in a from-scratch OS.

---

## 3. The roadmap — phases, in order. Don't skip ahead.

Realistic pace for a beginner learning a bit each day: **months, not days.** Each phase = a checkpoint you can screenshot and be proud of.

### Phase 0 — Foundations (2–4 weeks)
**Learn:** How a CPU works (binary, registers, RAM), real mode vs protected mode, how a PC boots (BIOS/UEFI → bootloader → kernel), C pointers/structs, terminal.
**Checkpoint:** ✅ Can write C programs on Linux, compile and run them, use `make`, save work to GitHub.
**Free resources:** OSDev Wiki (wiki.osdev.org) "Getting Started", Ben Eater CPU videos, any C crash course (freeCodeCamp).

### Phase 1 — Bootloader "Hello World" (a few days) ⭐ START HERE
**Learn:** Write 512 bytes of assembly that prints text on boot and stops the CPU safely.
**Checkpoint:** ✅ QEMU boots and shows YOUR message. Code included in this starter kit (`boot/boot.asm` — run it today, see instructions at bottom).

### Phase 2 — Your first kernel in C (2–6 weeks)
**Learn:** Switch CPU from 16-bit boot mode to 32-bit protected mode (GDT), write a kernel in C, print colored text directly to screen memory (VGA text mode 0xB8000), handle **interrupts** (IDT), read the **keyboard** (PS/2 driver — type letters!).
**Checkpoint:** ✅ Your OS boots, prints fancy text, and you can type on it with a working shell that echoes/clears/prints.

### Phase 3 — Memory (this is where it gets real) (1–3 months)
**Learn:** Paging (virtual memory), divide RAM into pages, write a **heap allocator** (`kmalloc` — your OS's version of `malloc`), stack.
**Checkpoint:** ✅ Kernel can allocate memory on demand without crashing.

### Phase 4 — Drivers + multitasking (2–6 months)
**Learn:** Timer interrupts (PIT), a simple **scheduler** (switch between tasks, like mini-multitasking), screen driver upgrades, mouse (PS/2) driver.
**Checkpoint:** ✅ Two "tasks" run at the same time; clock ticks; mouse moves a cursor.

### Phase 5 — Filesystem (2–6 months)
**Learn:** Read a disk (ATA), implement or read a simple filesystem — easiest path: load a **tar/initramfs** archive into RAM at boot, or read a FAT partition. This is how your OS gets files/programs.
**Checkpoint:** ✅ OS loads a text file / program from "disk" at boot.

### Phase 6 — ⭐ YOUR DESIGN (the fun part — plan it from day 1, code it here)
**Learn:** Switch from text mode to **graphics mode (framebuffer)**, write pixel/rectangle/circle drawing, implement a simple bitmap font, then:
- a **window manager** (draggable windows, corner buttons in YOUR shapes)
- an **orb / dock / radial menu** that is unlike Windows/macOS
- icons (converted to bitmap arrays in C), animations, your color system
**Checkpoint:** ✅ A moving mouse, draggable windows with your logo/colors, a menu that opens YOUR way.

### Phase 7 — Userspace & apps (ongoing, forever project)
**Learn:** System calls (apps ask kernel for things), load programs (ELF loader), write your own shell, calculator, paint app, text editor — all in YOUR design language.
**Checkpoint:** ✅ You boot your OS and draw in your own Paint app.

### Phase 8 — Polish (later / advanced)
USB boot on a real spare PC, PC-speaker sounds, your own installer, networking/Wi-Fi (very hard — teams of people work on this in Linux; treat as a long-term dream goal).

---

## 4. Making it MINE — your design bible

Fill in `DESIGN-BIBLE.md` in this kit *before* you code Phase 6. A unique design is a set of rules, not just a wallpaper. Decide:

1. **Name & logo** — one word, one symbol. Draw it 20 ugly versions first.
2. **Shapes** — Windows = sharp rectangles. macOS = soft rectangles. You = ? Circles? Capsules/pills? Blobs with wobbly edges? Hexagons? *Pick one shape family and use it everywhere* — that's what makes it feel like one person's design.
3. **Layout** — Where is the menu? A corner orb? A ring in the middle? A side eye? A floating bubble that follows you? Where do windows open?
4. **Colors** — 1 main, 1 accent, dark/light backgrounds, text color. Test contrast (text must be readable).
5. **Typography** — You'll implement a small bitmap font yourself. Squarish? Rounded? Pixelated?
6. **Motion** — Windows pop, slide, melt, grow from the orb? Slow or snappy?
7. **Sound** — Boot chime? Click sounds? (PC speaker/square wave at first)
8. **Icons** — One style only (thick outline, filled, pixel). Draw all at the same size/grid.

**Example spark (steal or replace): "ORBIT"** — a glowing orb in the bottom-center. Click it → apps appear in a ring around it. Windows are pill-shaped capsules with a circular close-button that *is* a tiny planet. Colors: deep space purple + acid lime. Everything floats with soft shadows. Nobody else's OS looks like that — *that's the point.*

Design first in Figma/paper, *then* code each screen one piece at a time: background → dock/orb → window frame → button → icon → text.

---

## 5. Your first run — TODAY (Phase 1)

You already have it in this kit: `boot/boot.asm` + `boot/Makefile`

```bash
cd my-os/boot
make run
```
This builds a floppy image and boots it in QEMU. You should see your message on a black screen. Change the text, the color, break it, fix it — that's learning #1.

Then move to Phase 0 (C basics) and Phase 2 (OSDev "Bare Bones" tutorial) — **do not try to build the GUI yet.** Every OS-dev does the boring text-screen steps first. It's the price of the magic later.

## 6. Golden rules

1. **Test in QEMU first.** Never overwrite your main PC's disk.
2. **Commit to Git after every tiny win** ("keyboard works", "text is green").
3. **One checkpoint at a time.** GUI before memory = weeks of pain.
4. **Crash = normal.** Your OS will triple-fault and reboot. Note what you changed last. That's the bug 90% of the time.
5. **Read the OSDev Wiki like a textbook** — for every phase there is a page: GDT, IDT, Paging, ATA, PS/2 Keyboard, Framebuffer.
6. **Keep a journal** — what worked, what crashed, your design sketches. In 6 months you'll thank yourself.

## 7. Best free resources (in order)

1. **OSDev Wiki** — wiki.osdev.org → "Getting Started" → "Bare Bones" (your main textbook)
2. **Writing a Simple Operating System in Assembly** — (bootloader deep-dive)
3. **xv6 (MIT)** — read a *real* teaching OS kernel after Phase 3
4. **Phil Opp's Blog OS** — beautiful Rust alternative if you ever switch languages
5. **Ben Eater** (YouTube) — how CPUs actually work
6. **freeCodeCamp C course** — Phase 0 C basics
7. **Linux From Scratch** — read *after* your own kernel boots; shows how a distro is assembled

---

**You don't need permission or a team to start. You need: C, patience, QEMU, and your design bible.**
Next step when you're ready: ask me to walk you through Phase 0 lesson-by-lesson, or Phase 2's first C kernel.
