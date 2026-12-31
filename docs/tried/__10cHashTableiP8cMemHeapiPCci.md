# cHashTable's constructor from a capacity (0x803779B8)

Allocates room for the entries and starts with none in use. Exact since 2026-12-31 through one labelled fake match, the same as in the copy constructor. EA's own form is still open.

The target multiplies the capacity where it arrives, in r4, and saves only the object, in r31. The percentages are from trial.py. The target has 23 instructions.

| Variant | Match | Result |
|---|---:|---|
| Members set in the body, the entries allocated as bytes or as `Entry[capacity]` | 51.1% (45.3% in objdiff) | 24 instructions. Copies the capacity to r0 first and saves two registers. The same with the first two members in an initialiser list, the size from the member, or the first two stores exchanged. |
| The size in a local, rounded up to a multiple of 4 in an `if`, with `& ~3`, `% 4` or an odd part | 87.0% | 23 instructions. |
| `if (line * 2 & 1) line = 0;` in front of the allocation (used, `// FAKEMATCH:`) | exact | |
