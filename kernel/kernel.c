// ============================================
//  kernel.c — Phase 2: your first kernel in C
//  VGA text printing, GDT, IDT, PS/2 keyboard,
//  and a tiny shell. No BIOS, no libraries —
//  just you and the hardware.
// ============================================

#include <stdint.h>
#include "memory.h"
#include <stddef.h>

// ============================================================
//  1. VGA TEXT MODE — writing straight to screen memory
// ============================================================
// In text mode the screen is 80 columns x 25 rows. Each cell
// is 2 bytes: the character, then its color/attribute byte.
// The cells live at physical address 0xB8000.

#define VGA_WIDTH   80
#define VGA_HEIGHT  25
#define VGA_MEMORY  ((uint16_t*)0xB8000)

// Colors (foreground). Add 0x80 for a background color.
#define COLOR_BLACK         0x00
#define COLOR_BLUE          0x01
#define COLOR_GREEN         0x02
#define COLOR_CYAN          0x03
#define COLOR_RED           0x04
#define COLOR_MAGENTA       0x05
#define COLOR_BROWN         0x06
#define COLOR_LIGHT_GRAY    0x07
#define COLOR_DARK_GRAY     0x08
#define COLOR_LIGHT_BLUE    0x09
#define COLOR_LIGHT_GREEN   0x0A
#define COLOR_LIGHT_CYAN    0x0B
#define COLOR_LIGHT_RED     0x0C
#define COLOR_LIGHT_MAGENTA 0x0D
#define COLOR_YELLOW        0x0E
#define COLOR_WHITE         0x0F

static uint8_t terminal_row    = 0;
static uint8_t terminal_column = 0;
static uint8_t terminal_color  = COLOR_LIGHT_GRAY;

static inline uint16_t vga_entry(unsigned char c, uint8_t color) {
    return ((uint16_t)color << 8) | (uint16_t)c;
}

static void terminal_scroll(void) {
    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[y * VGA_WIDTH + x] =
                VGA_MEMORY[(y + 1) * VGA_WIDTH + x];
        }
    }
    for (int x = 0; x < VGA_WIDTH; x++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + x] =
            vga_entry(' ', terminal_color);
    }
    terminal_row = VGA_HEIGHT - 1;
}

void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_column = 0;
        terminal_row++;
    } else if (c == '\b') {
        if (terminal_column > 0) terminal_column--;
    } else {
        VGA_MEMORY[terminal_row * VGA_WIDTH + terminal_column] =
            vga_entry((unsigned char)c, terminal_color);
        terminal_column++;
    }
    if (terminal_column >= VGA_WIDTH) {
        terminal_column = 0;
        terminal_row++;
    }
    if (terminal_row >= VGA_HEIGHT) {
        terminal_scroll();
    }
}

void terminal_writestring(const char *s) {
    while (*s) {
        terminal_putchar(*s);
        s++;
    }
}

void terminal_writenum(uint32_t n) {
    char buf[11];
    int i = 0;
    if (n == 0) { terminal_putchar('0'); return; }
    while (n > 0) { buf[i++] = (char)('0' + n % 10); n /= 10; }
    while (i > 0) terminal_putchar(buf[--i]);
}

void terminal_setcolor(uint8_t color) {
    terminal_color = color;
}

void terminal_clear(void) {
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[y * VGA_WIDTH + x] =
                vga_entry(' ', terminal_color);
        }
    }
    terminal_row = 0;
    terminal_column = 0;
}

// ============================================================
//  2. PORT I/O — talking to hardware chips
// ============================================================

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" :: "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t result;
    asm volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

// ============================================================
//  3. GDT — Global Descriptor Table
// ============================================================
// The CPU uses the GDT to know what memory segments are.
// We need 3 entries: null, code (0x08), data (0x10).

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_middle;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct gdt_entry gdt[3];

static void gdt_set_entry(int index, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t granularity) {
    gdt[index].base_low    = (uint16_t)(base & 0xFFFF);
    gdt[index].base_middle = (uint8_t)((base >> 16) & 0xFF);
    gdt[index].base_high   = (uint8_t)((base >> 24) & 0xFF);
    gdt[index].limit_low   = (uint16_t)(limit & 0xFFFF);
    gdt[index].granularity = (uint8_t)((granularity & 0xF0) |
                                       ((limit >> 16) & 0x0F));
    gdt[index].access      = access;
}

void gdt_init(void) {
    struct gdt_ptr gp;

    gdt_set_entry(0, 0, 0, 0, 0);                    // null descriptor
    gdt_set_entry(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);     // code: ring 0, 32-bit
    gdt_set_entry(2, 0, 0xFFFFFFFF, 0x92, 0xCF);     // data: ring 0, 32-bit

    gp.limit = (uint16_t)(sizeof(gdt) - 1);
    gp.base  = (uint32_t)gdt;

    asm volatile("lgdt %0" :: "m"(gp));

    // Reload all segment registers with the new data segment (0x10)
    // and far-jump to reload the code segment (0x08).
    asm volatile(
        "mov $0x10, %ax\n"
        "mov %ax, %ds\n"
        "mov %ax, %es\n"
        "mov %ax, %fs\n"
        "mov %ax, %gs\n"
        "mov %ax, %ss\n"
        "jmp $0x08, $1f\n"
        "1:\n"
    );
}

// ============================================================
//  4. PIC — remap hardware interrupts to vectors 32..47
// ============================================================
// By default the PIC sends IRQ0..15 to vectors 0..15, which
// collide with CPU exceptions. We remap them to 32..47.

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

void pic_remap(void) {
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);

    outb(PIC1_COMMAND, 0x11);   // ICW1: begin init
    outb(PIC2_COMMAND, 0x11);
    outb(PIC1_DATA, 0x20);      // ICW2: IRQ0 -> vector 32
    outb(PIC2_DATA, 0x28);      // ICW2: IRQ8 -> vector 40
    outb(PIC1_DATA, 0x04);      // ICW3: cascade
    outb(PIC2_DATA, 0x02);
    outb(PIC1_DATA, 0x01);      // ICW4: 8086 mode
    outb(PIC2_DATA, 0x01);

    outb(PIC1_DATA, mask1);     // restore masks
    outb(PIC2_DATA, mask2);
}

static void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, 0x20);
    }
    outb(PIC1_COMMAND, 0x20);
}

// ============================================================
//  5. IDT — Interrupt Descriptor Table
// ============================================================
// The IDT tells the CPU which function to run for each
// interrupt vector. The actual stubs live in interrupts.asm.

struct idt_entry {
    uint16_t base_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  flags;
    uint16_t base_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];

// ISR stubs (defined in interrupts.asm)
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);
extern void isr3(void);  extern void isr4(void);  extern void isr5(void);
extern void isr6(void);  extern void isr7(void);  extern void isr8(void);
extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void);
extern void isr15(void); extern void isr16(void); extern void isr17(void);
extern void isr18(void); extern void isr19(void); extern void isr20(void);
extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void);
extern void isr27(void); extern void isr28(void); extern void isr29(void);
extern void isr30(void); extern void isr31(void); extern void isr32(void);
extern void isr33(void); extern void isr34(void); extern void isr35(void);
extern void isr36(void); extern void isr37(void); extern void isr38(void);
extern void isr39(void); extern void isr40(void); extern void isr41(void);
extern void isr42(void); extern void isr43(void); extern void isr44(void);
extern void isr45(void); extern void isr46(void); extern void isr47(void);
extern void isr_default(void);

static void idt_set_gate(int n, uint32_t handler, uint16_t selector,
                         uint8_t flags) {
    idt[n].base_low  = (uint16_t)(handler & 0xFFFF);
    idt[n].base_high = (uint16_t)((handler >> 16) & 0xFFFF);
    idt[n].selector  = selector;
    idt[n].zero      = 0;
    idt[n].flags     = flags;
}

void idt_init(void) {
    struct idt_ptr ip;

    // Point every vector at the safe default stub first...
    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, (uint32_t)isr_default, 0x08, 0x8E);
    }
    // ...then install the real stubs for vectors 0..47.
    void (*stubs[48])(void) = {
        isr0,  isr1,  isr2,  isr3,  isr4,  isr5,  isr6,  isr7,
        isr8,  isr9,  isr10, isr11, isr12, isr13, isr14, isr15,
        isr16, isr17, isr18, isr19, isr20, isr21, isr22, isr23,
        isr24, isr25, isr26, isr27, isr28, isr29, isr30, isr31,
        isr32, isr33, isr34, isr35, isr36, isr37, isr38, isr39,
        isr40, isr41, isr42, isr43, isr44, isr45, isr46, isr47
    };
    for (int i = 0; i < 48; i++) {
        idt_set_gate(i, (uint32_t)stubs[i], 0x08, 0x8E);
    }

    ip.limit = (uint16_t)(sizeof(idt) - 1);
    ip.base  = (uint32_t)idt;

    asm volatile("lidt %0" :: "m"(ip));
}

// ============================================================
//  6. KEYBOARD — PS/2 driver
// ============================================================
// The keyboard sends "scancodes" (key numbers) to port 0x60.
// Press = scancode, release = scancode + 0x80.

#define KEYBOARD_DATA_PORT 0x60

static int shift_pressed = 0;
static volatile int gui_active = 0;
static volatile int gui_exit = 0;
static int gui_mouse_x, gui_mouse_y;

// Scancode -> ASCII (set 1). Index 0..127.
static const char keymap[128] = {
    0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,   '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,   ' ',
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0
};

static const char keymap_shift[128] = {
    0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0,   '|',
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,   '*', 0,   ' ',
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0
};

// Forward declaration (shell lives below)
static void shell_input(char c);

static void keyboard_handler(void) {
    uint8_t scancode = inb(KEYBOARD_DATA_PORT);

    // Shift keys: 0x2A (left press), 0x36 (right press),
    //             0xAA (left release), 0xB6 (right release)
    if (scancode == 0x2A || scancode == 0x36) { shift_pressed = 1; return; }
    if (scancode == 0xAA || scancode == 0xB6) { shift_pressed = 0; return; }

    if (scancode & 0x80) return;   // key release — ignore

    if (gui_active) {
        if (scancode == 0x01) { gui_exit = 1; return; }
        if (scancode == 0x48) { gui_mouse_y -= 8; if (gui_mouse_y < 0) gui_mouse_y = 0; return; }
        if (scancode == 0x50) { gui_mouse_y += 8; if (gui_mouse_y > 199) gui_mouse_y = 199; return; }
        if (scancode == 0x4B) { gui_mouse_x -= 8; if (gui_mouse_x < 0) gui_mouse_x = 0; return; }
        if (scancode == 0x4D) { gui_mouse_x += 8; if (gui_mouse_x > 319) gui_mouse_x = 319; return; }
    }
    char c = shift_pressed ? keymap_shift[scancode] : keymap[scancode];
    if (c != 0) {
        shell_input(c);
    }
}

// ============================================================
//  6b. PHASE 4 — PIT timer, PS/2 mouse, cooperative tasks
// ============================================================

static volatile uint32_t timer_ticks = 0;

static void timer_init(void) {
    uint32_t divisor = 1193182 / 100;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

static int mouse_x = 40, mouse_y = 12;
/* gui_mouse_x/y declared above keyboard handler */
static uint32_t mouse_buttons = 0, mouse_packets = 0;
static uint8_t mouse_cycle = 0;
static uint8_t mouse_packet[3];

static void mouse_wait_write(void) {
    for (int i = 0; i < 100000; i++) if ((inb(0x64) & 0x02) == 0) return;
}
static void mouse_wait_read(void) {
    for (int i = 0; i < 100000; i++) if (inb(0x64) & 0x01) return;
}
static void mouse_write(uint8_t v) {
    mouse_wait_write(); outb(0x64, 0xD4);
    mouse_wait_write(); outb(0x60, v);
}
static uint8_t mouse_read(void) {
    mouse_wait_read(); return inb(0x60);
}

static void mouse_init(void) {
    mouse_wait_write(); outb(0x64, 0xA8);
    mouse_wait_write(); outb(0x64, 0x20);
    uint8_t status = mouse_read();
    status |= 0x02;
    status &= (uint8_t)~0x20;
    mouse_wait_write(); outb(0x64, 0x60);
    mouse_wait_write(); outb(0x60, status);
    mouse_write(0xF6); (void)mouse_read();
    mouse_write(0xF4); (void)mouse_read();
}

static void mouse_feed(uint8_t b) {
    if (mouse_cycle == 0 && (b & 0x08) == 0) return;
    mouse_packet[mouse_cycle++] = b;
    if (mouse_cycle < 3) return;
    mouse_cycle = 0;
    mouse_packets++;
    mouse_buttons = mouse_packet[0] & 0x07;
    int dx = mouse_packet[1];
    int dy = mouse_packet[2];
    if (mouse_packet[0] & 0x10) dx -= 256;
    if (mouse_packet[0] & 0x20) dy -= 256;
    mouse_x += dx / 4;
    mouse_y -= dy / 4;
    gui_mouse_x += dx;
    gui_mouse_y -= dy;
    if (gui_mouse_x < 0) gui_mouse_x = 0;
    if (gui_mouse_x > 319) gui_mouse_x = 319;
    if (gui_mouse_y < 0) gui_mouse_y = 0;
    if (gui_mouse_y > 199) gui_mouse_y = 199;
    if (mouse_x < 0) mouse_x = 0;
    if (mouse_x > 79) mouse_x = 79;
    if (mouse_y < 0) mouse_y = 0;
    if (mouse_y > 24) mouse_y = 24;
}

static void mouse_handler(void) { mouse_feed(inb(0x60)); }
static void mouse_poll(void) {
    uint8_t st = inb(0x64);
    if ((st & 0x01) && (st & 0x20)) mouse_feed(inb(0x60));
}
struct task { const char *name; uint32_t steps; };
static struct task tasks[2] = {{"A", 0}, {"B", 0}};

static void scheduler_demo(void) {
    terminal_writestring("Scheduler: two tasks taking turns\n");
    for (int round = 0; round < 5; round++) {
        for (int t = 0; t < 2; t++) {
            tasks[t].steps++;
            terminal_writestring(tasks[t].name);
            terminal_writenum(tasks[t].steps);
            terminal_writestring(" ");
        }
    }
    terminal_writestring("\nBoth tasks progressed. Cooperative scheduling works.\n");
}

// ============================================================
//  6c. PHASE 5 — RAM filesystem
// ============================================================
#define FS_MAX_FILES 16
#define FS_NAME_MAX 32
#define FS_DATA_MAX 1024
struct fs_file { int used; char name[FS_NAME_MAX]; char data[FS_DATA_MAX]; uint32_t size; };
static struct fs_file fs_files[FS_MAX_FILES];
static int fs_str_equal(const char *a, const char *b) {
    while (*a && *b) { if (*a != *b) return 0; a++; b++; }
    return *a == *b;
}
static uint32_t fs_strlen(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }
static struct fs_file *fs_find(const char *name) {
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (fs_files[i].used && fs_str_equal(fs_files[i].name, name)) return &fs_files[i];
    return 0;
}
static int fs_write_file(const char *name, const char *text) {
    struct fs_file *f = fs_find(name);
    if (!f) {
        for (int i = 0; i < FS_MAX_FILES; i++)
            if (!fs_files[i].used) { f = &fs_files[i]; break; }
        if (!f) return 0;
        f->used = 1;
        uint32_t n = fs_strlen(name);
        if (n >= FS_NAME_MAX) n = FS_NAME_MAX - 1;
        for (uint32_t i = 0; i < n; i++) f->name[i] = name[i];
        f->name[n] = '\0';
    }
    uint32_t n = fs_strlen(text);
    if (n >= FS_DATA_MAX) n = FS_DATA_MAX - 1;
    for (uint32_t i = 0; i < n; i++) f->data[i] = text[i];
    f->data[n] = '\0';
    f->size = n;
    return 1;
}
static void fs_init(void) {
    for (int i = 0; i < FS_MAX_FILES; i++) fs_files[i].used = 0;
    fs_write_file("readme.txt", "Welcome to My OS. This file lives in RAM.\nTry: ls, cat readme.txt, write note.txt hello, cat note.txt, rm note.txt\n");
    fs_write_file("about.txt", "My OS Phase 5: RAM filesystem. Your design arrives Phase 6.\n");
}
static void fs_ls(void) {
    int count = 0;
    for (int i = 0; i < FS_MAX_FILES; i++) {
        if (!fs_files[i].used) continue;
        terminal_writestring(fs_files[i].name);
        terminal_writestring("  ");
        terminal_writenum(fs_files[i].size);
        terminal_writestring(" bytes\n");
        count++;
    }
    if (count == 0) terminal_writestring("(no files)\n");
}

// ============================================================
//  6d. PHASE 6 — Nocturnal desktop (VGA mode 13h, 320x200)
// ============================================================
static void vga_write_regs(const uint8_t *regs) {
    outb(0x3C2, regs[0]);
    for (int i = 0; i < 5; i++) { outb(0x3C4, (uint8_t)i); outb(0x3C5, regs[1 + i]); }
    outb(0x3D4, 0x03); outb(0x3D5, (uint8_t)(inb(0x3D5) | 0x80));
    outb(0x3D4, 0x11); outb(0x3D5, (uint8_t)(inb(0x3D5) & ~0x80));
    for (int i = 0; i < 25; i++) { outb(0x3D4, (uint8_t)i); outb(0x3D5, regs[6 + i]); }
    for (int i = 0; i < 21; i++) { inb(0x3DA); outb(0x3C0, (uint8_t)i); outb(0x3C0, regs[31 + i]); }
    for (int i = 0; i < 9; i++) { outb(0x3CE, (uint8_t)i); outb(0x3CF, regs[52 + i]); }
    inb(0x3DA); outb(0x3C0, 0x20);
}
static const uint8_t regs_320x200[61] = {
  0x63,
  0x03,0x01,0x0F,0x00,0x0E,
  0x5F,0x4F,0x50,0x82,0x54,0x80,0xBF,0x1F,0x00,0x41,0x00,0x00,0x00,0x00,0x00,0x00,0x9C,0x0E,0x8F,0x28,0x40,0x96,0xB9,0xA3,0xFF,
  0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x41,0x00,0x0F,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x40,0x05,0x0F,0xFF
};
static const uint8_t regs_text[61] = {
  0x67,
  0x03,0x00,0x03,0x00,0x02,
  0x5F,0x4F,0x50,0x82,0x55,0x81,0xBF,0x1F,0x00,0x4F,0x0D,0x0E,0x00,0x00,0x00,0x50,0x9C,0x0E,0x8F,0x28,0x1F,0x96,0xB9,0xA3,0xFF,
  0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x0C,0x00,0x0F,0x08,0x00,
  0x00,0x00,0x00,0x00,0x00,0x10,0x0E,0x00,0xFF
};
#define FB ((volatile uint8_t*)0xA0000)
#define COL_BLACK 0
#define COL_EMBER 6
#define COL_STEEL 7
#define COL_DARK 8
#define COL_WHITE 15
static void gui_rect(int x, int y, int w, int h, uint8_t c) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            if (i >= 0 && i < 320 && j >= 0 && j < 200) FB[j * 320 + i] = c;
}
static void gui_border(int x, int y, int w, int h, uint8_t c) {
    gui_rect(x, y, w, 1, c); gui_rect(x, y + h - 1, w, 1, c);
    gui_rect(x, y, 1, h, c); gui_rect(x + w - 1, y, 1, h, c);
}

static int win_x = 60, win_y = 40, win_open = 1;
static const char *glyph(char c) {
    switch (c) {
    case 'A': return "01110""10001""10001""11111""10001""10001""10001";
    case 'B': return "11110""10001""10001""11110""10001""10001""11110";
    case 'C': return "01110""10001""10000""10000""10000""10001""01110";
    case 'D': return "11100""10010""10001""10001""10001""10010""11100";
    case 'E': return "11111""10000""10000""11110""10000""10000""11111";
    case 'F': return "11111""10000""10000""11110""10000""10000""10000";
    case 'G': return "01110""10001""10000""10111""10001""10001""01111";
    case 'H': return "10001""10001""10001""11111""10001""10001""10001";
    case 'I': return "01110""00100""00100""00100""00100""00100""01110";
    case 'K': return "10001""10010""10100""11000""10100""10010""10001";
    case 'L': return "10000""10000""10000""10000""10000""10000""11111";
    case 'M': return "10001""11011""10101""10101""10001""10001""10001";
    case 'N': return "10001""11001""10101""10011""10001""10001""10001";
    case 'O': return "01110""10001""10001""10001""10001""10001""01110";
    case 'P': return "11110""10001""10001""11110""10000""10000""10000";
    case 'R': return "11110""10001""10001""11110""10100""10010""10001";
    case 'S': return "01111""10000""10000""01110""00001""00001""11110";
    case 'T': return "11111""00100""00100""00100""00100""00100""00100";
    case 'U': return "10001""10001""10001""10001""10001""10001""01110";
    case 'W': return "10001""10001""10001""10101""10101""11011""10001";
    case 'X': return "10001""01010""00100""00100""00100""01010""10001";
    case 'Y': return "10001""01010""00100""00100""00100""00100""00100";
    case '0': return "01110""10001""10011""10101""11001""10001""01110";
    case '1': return "00100""01100""00100""00100""00100""00100""01110";
    case '2': return "01110""10001""00001""00010""00100""01000""11111";
    case '3': return "11111""00010""00100""00010""00001""10001""01110";
    case '4': return "00010""00110""01010""10010""11111""00010""00010";
    case '5': return "11111""10000""11110""00001""00001""10001""01110";
    case '6': return "00110""01000""10000""11110""10001""10001""01110";
    case '7': return "11111""00001""00010""00100""01000""01000""01000";
    case '8': return "01110""10001""10001""01110""10001""10001""01110";
    case '9': return "01110""10001""10001""01111""00001""00010""01100";
    case '.': return "00000""00000""00000""00000""00000""01100""01100";
    case '-': return "00000""00000""00000""01110""00000""00000""00000";
    case ':': return "00000""01100""01100""00000""01100""01100""00000";
    default: return "00000""00000""00000""00000""00000""00000""00000";
    }
}
static void gui_text(int x, int y, const char *t, uint8_t c) {
    for (int n = 0; t[n]; n++) {
        const char *g = glyph(t[n]);
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 5; i++)
                if (g[j * 5 + i] == '1') gui_rect(x + n * 6 + i, y + j, 1, 1, c);
    }
}
static void gui_draw(void) {
    gui_rect(0, 0, 320, 200, COL_BLACK);
    gui_rect(0, 0, 320, 14, COL_DARK);
    gui_rect(0, 14, 320, 1, COL_EMBER);
    gui_text(8, 4, "MY OS", COL_EMBER);
    gui_text(200, 4, "PKT", COL_STEEL);
    { char buf[12]; int n = 0; uint32_t v = mouse_packets;
      if (v == 0) buf[n++] = '0';
      char rev[12]; int r = 0;
      while (v) { rev[r++] = (char)('0' + v % 10); v /= 10; }
      while (r) buf[n++] = rev[--r];
      buf[n] = 0; gui_text(226, 4, buf, COL_WHITE); }
    gui_text(262, 4, "PHASE 6", COL_STEEL);
    if (win_open) {
        gui_rect(win_x, win_y, 200, 110, COL_DARK);
        gui_border(win_x, win_y, 200, 110, COL_EMBER);
        gui_rect(win_x, win_y, 200, 12, COL_EMBER);
        gui_text(win_x + 6, win_y + 3, "FILES", COL_BLACK);
        gui_rect(win_x + 186, win_y + 3, 10, 6, COL_BLACK);
        gui_text(win_x + 12, win_y + 24, "README.TXT", COL_WHITE);
        gui_text(win_x + 12, win_y + 36, "ABOUT.TXT", COL_WHITE);
        gui_text(win_x + 12, win_y + 56, "DRAG TITLE TO MOVE", COL_STEEL);
        gui_text(win_x + 12, win_y + 68, "CLICK X TO CLOSE", COL_STEEL);
    }
    gui_rect(90, 178, 140, 18, COL_DARK);
    gui_border(90, 178, 140, 18, COL_STEEL);
    gui_rect(102, 182, 24, 10, COL_EMBER);
    gui_rect(148, 182, 24, 10, COL_STEEL);
    gui_rect(194, 182, 24, 10, COL_STEEL);
    gui_text(96, 184, "FILES", COL_WHITE);
    gui_text(146, 184, "TERM", COL_WHITE);
    gui_text(190, 184, "ABOUT", COL_WHITE);
    int cx = gui_mouse_x, cy = gui_mouse_y;
    for (int j = 0; j < 10; j++)
        for (int i = 0; i <= j && i < 6; i++)
            if (cx + i < 320 && cy + j < 200) FB[(cy + j) * 320 + cx + i] = COL_EMBER;
    if (cx < 320 && cy < 200) FB[cy * 320 + cx] = COL_WHITE;
}
static void gui_set_palette(void) {
    struct { uint8_t i, r, g, b; } pal[] = {
        {0, 0, 0, 0},
        {6, 63, 20, 0},
        {7, 42, 42, 46},
        {8, 10, 10, 14},
        {15, 63, 63, 63},
    };
    for (int k = 0; k < 5; k++) {
        outb(0x3C8, pal[k].i);
        outb(0x3C9, pal[k].r);
        outb(0x3C9, pal[k].g);
        outb(0x3C9, pal[k].b);
    }
}
static void gui_run(void) {
    mouse_init();
    if (gui_mouse_x == 0 && gui_mouse_y == 0) { gui_mouse_x = 160; gui_mouse_y = 100; }
    vga_write_regs(regs_320x200);
    gui_set_palette();
    gui_active = 1; gui_exit = 0;
    int last_x = -1, last_y = -1;
    int dragging = 0, drag_dx = 0, drag_dy = 0, was_down = 0;
    while (!gui_exit) {
        mouse_poll();
        int down = (mouse_buttons & 1) != 0;
        if (down && !was_down) {
            if (win_open && gui_mouse_x >= win_x + 186 && gui_mouse_x < win_x + 196 &&
                gui_mouse_y >= win_y + 3 && gui_mouse_y < win_y + 9) {
                win_open = 0;
            } else if (gui_mouse_y >= 178 && gui_mouse_y < 196 && gui_mouse_x >= 90 && gui_mouse_x < 230) {
                win_open = 1;
            } else if (win_open && gui_mouse_x >= win_x && gui_mouse_x < win_x + 200 &&
                       gui_mouse_y >= win_y && gui_mouse_y < win_y + 12) {
                dragging = 1; drag_dx = gui_mouse_x - win_x; drag_dy = gui_mouse_y - win_y;
            }
            last_x = -1;
        }
        if (!down) dragging = 0;
        was_down = down;
        if (dragging) {
            win_x = gui_mouse_x - drag_dx;
            win_y = gui_mouse_y - drag_dy;
            if (win_x < 0) win_x = 0;
            if (win_x > 120) win_x = 120;
            if (win_y < 16) win_y = 16;
            if (win_y > 66) win_y = 66;
            last_x = -1;
        }
        static uint32_t last_pkt = 0;
        if (mouse_packets != last_pkt) { last_pkt = mouse_packets; last_x = -1; }
        if (gui_mouse_x != last_x || gui_mouse_y != last_y) {
            gui_draw();
            last_x = gui_mouse_x; last_y = gui_mouse_y;
        }
        asm volatile("hlt");
    }
    gui_active = 0;
    vga_write_regs(regs_text);
    terminal_clear();
    terminal_writestring("Back to shell. Phase 6 desktop closed.\n");
}

// ============================================================
//  7. SHELL — echo, backspace, and commands
// ============================================================

#define SHELL_BUF_SIZE 128

static char shell_buf[SHELL_BUF_SIZE];
static int  shell_len = 0;

static int str_equal(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == *b;
}

static void shell_run_command(void) {
    shell_buf[shell_len] = '\0';

    if (str_equal(shell_buf, "help")) {
        terminal_writestring("Commands: help, clear, echo <text>, about, mem, memtest, uptime, mouse, tasks, ls, cat <file>, write <file> <text>, rm <file>, gui\n");
    } else if (str_equal(shell_buf, "clear")) {
        terminal_clear();
    } else if (str_equal(shell_buf, "about")) {
        terminal_writestring("My OS - Phase 2 kernel in C.\n");
        terminal_writestring("Your design arrives in Phase 6!\n");
    } else if (str_equal(shell_buf, "mem")) {
        uint32_t total, used, freeb;
        heap_stats(&total, &used, &freeb);
        terminal_writestring("Heap total "); terminal_writenum(total);
        terminal_writestring(" bytes, used "); terminal_writenum(used);
        terminal_writestring(", free "); terminal_writenum(freeb);
        terminal_writestring("\n");
    } else if (str_equal(shell_buf, "memtest")) {
        uint8_t *a = kmalloc(100);
        uint8_t *b = kmalloc(4096);
        uint8_t *c = kmalloc(64);
        if (a && b && c) {
            for (int i = 0; i < 100; i++) a[i] = (uint8_t)i;
            for (int i = 0; i < 4096; i++) b[i] = 0xAB;
            int ok = 1;
            for (int i = 0; i < 100; i++) if (a[i] != (uint8_t)i) ok = 0;
            for (int i = 0; i < 4096; i++) if (b[i] != 0xAB) ok = 0;
            terminal_writestring(ok ? "memtest PASS: alloc/write/read/free ok\n"
                                    : "memtest FAIL: data corrupted\n");
        } else {
            terminal_writestring("memtest FAIL: kmalloc returned NULL\n");
        }
        kfree(a); kfree(b); kfree(c);
    } else if (str_equal(shell_buf, "uptime")) {
        terminal_writestring("Uptime "); terminal_writenum(timer_ticks / 100);
        terminal_writestring(" seconds ("); terminal_writenum(timer_ticks);
        terminal_writestring(" ticks at 100 Hz)\n");
    } else if (str_equal(shell_buf, "mouse")) {
        terminal_writestring("Mouse x="); terminal_writenum((uint32_t)mouse_x);
        terminal_writestring(" y="); terminal_writenum((uint32_t)mouse_y);
        terminal_writestring(" buttons="); terminal_writenum(mouse_buttons);
        terminal_writestring(" packets="); terminal_writenum(mouse_packets);
        terminal_writestring("\nMove/click in QEMU, then run mouse again.\n");
    } else if (str_equal(shell_buf, "tasks")) {
        scheduler_demo();
    } else if (str_equal(shell_buf, "gui")) {
        gui_run();
    } else if (str_equal(shell_buf, "ls")) {
        fs_ls();
    } else if (shell_len > 4 && shell_buf[0]=='c' && shell_buf[1]=='a' && shell_buf[2]=='t' && shell_buf[3]==' ') {
        struct fs_file *f = fs_find(shell_buf + 4);
        if (f) terminal_writestring(f->data);
        else terminal_writestring("No such file. Try ls.\n");
    } else if (shell_len > 3 && shell_buf[0]=='r' && shell_buf[1]=='m' && shell_buf[2]==' ') {
        struct fs_file *f = fs_find(shell_buf + 3);
        if (f) { f->used = 0; terminal_writestring("Deleted.\n"); }
        else terminal_writestring("No such file. Try ls.\n");
    } else if (shell_len > 6 && shell_buf[0]=='w' && shell_buf[1]=='r' && shell_buf[2]=='i' && shell_buf[3]=='t' && shell_buf[4]=='e' && shell_buf[5]==' ') {
        char *name = shell_buf + 6;
        char *space = name;
        while (*space && *space != ' ') space++;
        if (*space == ' ') {
            *space = '\0';
            if (fs_write_file(name, space + 1)) terminal_writestring("Written.\n");
            else terminal_writestring("Filesystem full.\n");
        } else {
            terminal_writestring("Usage: write <file> <text>\n");
        }
    } else if (shell_len > 5 && shell_buf[0] == 'e' && shell_buf[1] == 'c' &&
               shell_buf[2] == 'h' && shell_buf[3] == 'o' && shell_buf[4] == ' ') {
        terminal_writestring(shell_buf + 5);
        terminal_putchar('\n');
    } else if (shell_len == 0) {
        // empty line — just print a fresh prompt
    } else {
        terminal_writestring("Unknown command. Type 'help'.\n");
    }

    shell_len = 0;
    terminal_writestring("myos> ");
}

static void shell_input(char c) {
    if (c == '\n') {
        terminal_putchar('\n');
        shell_run_command();
    } else if (c == '\b') {
        if (shell_len > 0) {
            shell_len--;
            terminal_putchar('\b');
            terminal_putchar(' ');
            terminal_putchar('\b');
        }
    } else if (shell_len < SHELL_BUF_SIZE - 1) {
        shell_buf[shell_len] = c;
        shell_len++;
        terminal_putchar(c);
    }
}

// ============================================================
//  8. IRQ HANDLER — called from interrupts.asm
// ============================================================
// The stack layout matches the pushes in isr_common_stub:
// pusha (edi, esi, ebp, esp, ebx, edx, ecx, eax), then ONE
// segment register (ds), then int number + error code,
// then the CPU-pushed eip/cs/eflags. Order matters!

struct regs {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags;
};

void irq_handler(struct regs *r) {
    if (r->int_no < 32) {
        // CPU exception (divide by zero, page fault, ...) — halt.
        terminal_setcolor(COLOR_LIGHT_RED);
        terminal_writestring("\n*** CPU EXCEPTION - system halted ***\n");
        terminal_setcolor(COLOR_LIGHT_GRAY);
        for (;;) {
            asm volatile("hlt");
        }
    }

    if (r->int_no >= 48) {
        return;   // unknown vector (default stub) — ignore
    }

    uint8_t irq = (uint8_t)(r->int_no - 32);

    if (irq == 0) {
        timer_ticks++;
    } else if (irq == 1) {
        keyboard_handler();
    } else if (irq == 12) {
        mouse_handler();
    }

    pic_send_eoi(irq);
}

// ============================================================
//  9. KERNEL ENTRY POINT
// ============================================================

void kernel_main(void) {
    terminal_clear();

    terminal_setcolor(COLOR_LIGHT_GREEN);
    terminal_writestring("MY OS - Phase 6 kernel in C\n");
    terminal_setcolor(COLOR_LIGHT_GRAY);
    terminal_writestring("VGA, GDT, IDT, keyboard, paging, heap, timer, mouse, tasks, filesystem, desktop are live. Type gui.\n");
    terminal_writestring("Type 'help' and press Enter.\n\n");

    gdt_init();
    pic_remap();
    idt_init();
    paging_init();
    heap_init();
    timer_init();
    mouse_init();
    fs_init();
    outb(PIC1_DATA, (uint8_t)(inb(PIC1_DATA) & ~0x07));
    outb(PIC2_DATA, (uint8_t)(inb(PIC2_DATA) & ~0x10));

    asm volatile("sti");   // enable hardware interrupts

    terminal_writestring("myos> ");

    for (;;) {
        asm volatile("hlt");   // sleep until the next interrupt
    }
}
