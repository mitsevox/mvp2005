# cHashTable::Transfer (0x80378290)

Writes the table to a buffer, or reads it back. Exact since 2026-12-31 through one labelled fake match, a second counter that nothing reads. EA's own form is still open.

The target keeps a zero in r29 next to the counter of the reading loop in r28. The percentages are from trial.py. The target has 182 instructions.

| Variant | Match | Result |
|---|---:|---|
| Two loops, the second counts with `i`, set to 0 with the other locals | 94.2% (98.3% in objdiff) | 181 instructions. One register for the counter and the zero; the store of the moved position is also one instruction later. |
| A counter of the loop's own, with or without `i` before it | 89.8% | 181 instructions. |
| A counter of the loop's own, and `++i` beside it (used, `// FAKEMATCH:`) | exact | `i` gets its register, and GCC drops the addition. |
