# Phase 3 — Memory ✅

Your kernel can now allocate memory on demand without crashing.

## What's new in `kernel/`

| File | What it does |
| --- | --- |
| `memory.h` | The contract: `paging_init`, `heap_init`, `kmalloc`, `kfree`, `heap_stats`. |
| `memory.c` | Paging (identity-map first 16 MB, CR3 + CR0) and a 1 MB free-list heap. |
| `kernel.c` | Calls `paging_init()` + `heap_init()` at boot; shell gains `mem` and `memtest`. |
| `Makefile` | Links `memory.o`. |

## The 2 ideas

1. **Paging** — the CPU translates every address through page tables.
   We identity-map the first 16 MB (virtual = physical), so the kernel,
   VGA memory (0xB8000), stack and heap keep working exactly where they
   are — but now the MMU is on, and later phases can protect memory,
   map devices, and give each task its own address space.
2. **Heap** — a 1 MB arena carved by a free-list allocator. `kmalloc`
   finds a free block, splits it if it's oversized, and returns
   16-byte-aligned memory. `kfree` returns it and merges neighbouring
   free blocks so the heap doesn't shred into confetti.

## Checkpoint

Boot it and run:

- `mem` — heap total / used / free in bytes
- `memtest` — allocates 100 + 4096 + 64 bytes, writes patterns,
  reads them back, frees everything. Must print `memtest PASS`.

- [ ] Banner says Phase 3, prompt appears (paging didn't triple-fault)
- [ ] `mem` shows 1048576 total
- [ ] `memtest` prints PASS, and `mem` after it shows used back near 0
- [ ] `help` / `echo` / `about` / `clear` still work

Next: Phase 4 — timer, scheduler, mouse.
