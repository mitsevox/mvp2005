# SNDARAM_alloc (GV4E69-rev0)

The address-ordered allocation table is scanned for the first fitting gap. An interior insertion moves the following records up one slot. Empty and tail ranges share the final pool-bound check.

| Form | Measurement |
| --- | --- |
| Scan interior gaps with a break for insertion, then check an empty or tail range | 64.47% objdiff. The compiler adds tests of the allocation count after the search and uses a smaller register save area. |

The target flows from its interior search directly to either insertion or the tail case. The source retains the readable first-fit search and the unit remains `NonMatching`.
