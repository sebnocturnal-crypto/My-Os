# Phase 4 — Timer, mouse, tasks

What changed:
- PIT timer at 100 Hz on IRQ0. `uptime` shows seconds and ticks.
- PS/2 mouse on IRQ12. Move/click inside QEMU, then run `mouse` to see x, y, buttons, packet count.
- Cooperative scheduler demo. `tasks` runs two tasks taking turns: A1 B1 A2 B2 ... Honest label: cooperative (tasks yield), not preemptive yet.

Checkpoint:
- Banner says Phase 4.
- `uptime` grows between runs.
- `mouse` packet count grows after moving the mouse in QEMU.
- `tasks` prints both tasks progressing.
- Old commands still work: help, mem, memtest.

Next: Phase 5 filesystem.
