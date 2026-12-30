/* ============================================================
   memory.c — Phase 3: Memory
   1. Paging: identity-map the first 16 MB (virtual = physical,
      so nothing moves), load CR3, set the paging bit in CR0.
   2. Heap: a 1 MB arena carved by a free-list allocator —
      kmalloc/kfree, the kernel's own malloc/free.
   ============================================================ */

#include "memory.h"

/* ---------------- Paging ---------------- */

#define PAGE_PRESENT 0x1
#define PAGE_WRITE   0x2
#define PAGE_SIZE    4096
#define MAPPED_MB    16

/* Page directory + one page table per mapped 4 MB.
   Must be 4 KB aligned — the CPU demands it. */
static uint32_t page_directory[1024] __attribute__((aligned(4096)));
static uint32_t page_tables[MAPPED_MB / 4][1024] __attribute__((aligned(4096)));

void paging_init(void) {
    /* Start with every directory entry "not present". */
    for (int i = 0; i < 1024; i++) {
        page_directory[i] = 0;
    }

    /* Identity-map the first 16 MB: page at virtual X lives at
       physical X, present + writable. Kernel, VGA (0xB8000),
       stack and heap all sit inside this range. */
    for (int t = 0; t < MAPPED_MB / 4; t++) {
        for (int p = 0; p < 1024; p++) {
            uint32_t addr = (uint32_t)(t * 1024 + p) * PAGE_SIZE;
            page_tables[t][p] = addr | PAGE_PRESENT | PAGE_WRITE;
        }
        page_directory[t] = (uint32_t)page_tables[t]
                          | PAGE_PRESENT | PAGE_WRITE;
    }

    /* Hand the directory to the CPU and switch paging on. */
    asm volatile("mov %0, %%cr3" :: "r"(page_directory));
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;            /* PG: paging enable */
    asm volatile("mov %0, %%cr0" :: "r"(cr0));
}

/* ---------------- Heap (kmalloc/kfree) ---------------- */

#define HEAP_SIZE (1024 * 1024)   /* 1 MB arena in .bss */

static uint8_t heap_arena[HEAP_SIZE] __attribute__((aligned(16)));

struct block {
    uint32_t size;          /* payload bytes after this header */
    struct block *next;     /* next block in address order */
    uint32_t free;          /* 1 = free, 0 = in use */
};

#define HEADER_SIZE ((sizeof(struct block) + 15) & ~15u)

static struct block *heap_head = NULL;

void heap_init(void) {
    heap_head = (struct block *)heap_arena;
    heap_head->size = HEAP_SIZE - HEADER_SIZE;
    heap_head->next = NULL;
    heap_head->free = 1;
}

void *kmalloc(size_t size) {
    if (size == 0) return NULL;
    size = (size + 15) & ~15u;    /* 16-byte alignment */

    for (struct block *b = heap_head; b; b = b->next) {
        if (!b->free || b->size < size) continue;

        /* Split the block if the leftover can hold another header
           plus a minimal payload; otherwise hand over the whole thing. */
        if (b->size >= size + HEADER_SIZE + 16) {
            struct block *rest =
                (struct block *)((uint8_t *)b + HEADER_SIZE + size);
            rest->size = b->size - size - HEADER_SIZE;
            rest->next = b->next;
            rest->free = 1;
            b->next = rest;
            b->size = size;
        }
        b->free = 0;
        return (uint8_t *)b + HEADER_SIZE;
    }
    return NULL;    /* heap full — caller must cope */
}

void kfree(void *ptr) {
    if (!ptr) return;
    struct block *b = (struct block *)((uint8_t *)ptr - HEADER_SIZE);
    b->free = 1;

    /* Merge every pair of neighbouring free blocks, so repeated
       alloc/free cycles don't shred the heap into confetti. */
    for (struct block *cur = heap_head; cur && cur->next; ) {
        if (cur->free && cur->next->free) {
            cur->size += HEADER_SIZE + cur->next->size;
            cur->next = cur->next->next;
        } else {
            cur = cur->next;
        }
    }
}

void heap_stats(uint32_t *total, uint32_t *used, uint32_t *free_bytes) {
    uint32_t u = 0, f = 0;
    for (struct block *b = heap_head; b; b = b->next) {
        if (b->free) f += b->size;
        else         u += b->size;
    }
    *total = HEAP_SIZE;
    *used = u;
    *free_bytes = f;
}
