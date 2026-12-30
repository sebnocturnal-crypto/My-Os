/* memory.h — Phase 3: paging + heap allocator */
#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stddef.h>

/* Identity-map the first 16 MB and turn paging on. */
void paging_init(void);

/* Set up the kernel heap (1 MB arena, free-list allocator). */
void heap_init(void);

/* Allocate `size` bytes (16-byte aligned). NULL if heap is full. */
void *kmalloc(size_t size);

/* Return a kmalloc'd block to the heap. NULL is ignored. */
void kfree(void *ptr);

/* Heap accounting for the shell's `mem` command. */
void heap_stats(uint32_t *total, uint32_t *used, uint32_t *free_bytes);

#endif
