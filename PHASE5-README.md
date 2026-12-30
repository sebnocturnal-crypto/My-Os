# Phase 5 — RAM filesystem

What changed:
- Files live in kernel memory: 16 files, 1 KB each.
- Boots with readme.txt and about.txt already on it.
- Commands: `ls`, `cat <file>`, `write <file> <text>`, `rm <file>`.
- Honest label: RAM disk. Files vanish on reboot. A disk driver for persistence comes later; the file API carries over.

Checkpoint:
- Banner says Phase 5.
- `ls` lists readme.txt and about.txt.
- `cat readme.txt` prints it.
- `write note.txt hello` then `cat note.txt` prints hello.
- `rm note.txt` then `ls` shows it gone.

Next: Phase 6 — your design. Graphics, windows, the look you choose.
