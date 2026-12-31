# cHashTable's copy constructor (0x80377944)

Copies the capacity and count and allocates the entries on the caller's heap. Exact since 2026-12-31 through one labelled fake match, a test that is never true. EA's own form is still open.

The target stores the two copied members before it works out the size of the entries. The percentages are from trial.py; all forms have the target's 29 instructions.

| Variant | Match | Result |
|---|---:|---|
| Members copied in the body, then the allocation as bytes or as `Entry[]` | 31.0% (90.0% in objdiff) | The source in r29 and the object in r30, the target has r30 and r31; the two size loads are in another order. |
| The size in a local, rounded up to a multiple of 4 in an `if`, with `& ~3`, `% 4` or an odd part | 89.7% | GCC drops the test. The capacity is stored behind the multiplication, the target stores it in front. |
| `if (line * 2 & 1) line = 0;` in front of the allocation (used, `// FAKEMATCH:`) | exact | GCC sees only late that it is never true, and it ends a block until then. |
