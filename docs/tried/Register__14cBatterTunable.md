# cBatterTunable::Register (0x801D71B8)

**Committed (2026-12-01, batter lane): 99.1% (objdiff), 93.9% by `trial.py`**, which counts the
unnamed relocations too. The registrations in the binary's order: the tag, the three spline groups,
the six contact-quality factors (weights in one loop, their ranges in a second), the three
pitch-attribute names (named, never registered), the two up/down angle weights, and the four
ball-speed weights with their ranges. The frame matches (`char name[100]`).

**What is left: two registers swapped in the first group.** The target keeps the first group's name
("LRInfluenceContactQuality") in r30 and "splinedata" in r29; ours has them the other way round,
which also moves the `lis` of one of them across the first `BeginGroup` call. Nothing after
the first `EndGroup` differs.

| # | Form | trial.py | Note |
|---|---|---|---|
| 1 | As committed | 93.9 | only the r29/r30 swap and named calls differ |
| 2 | `AddSpline(name, spline, desc)` inline in tunables.h passing "splinedata" | 93.9 | no change |
| 3 | `const char* spline = "splinedata";` local | 91.8 | one more instruction |
| 4 | `char name[128]` | 92.2 | frame differs; 100 is the target's size |
| 5 | Each group of names registered through an inline helper | 85.0 | 356 instructions against 345; 85.9 with the kind in a local |
| 6 | The group in a local | 92.9 to 93.5 | 348 instructions |
| 7 | A loop counter of its own in each loop | 92.8 | |
| 8 | An unsigned counter | 88.5 | |
| 9 | `BeginGroup` before the names are filled in | 83.5 | |

After #326 the committed form reads 96.2 by the same count. The two names tie in the compiler's
register choice: the group's name has 3 uses over 32 instructions and "splinedata" 8 over 80.
One instruction fewer in the group name's life would settle it the target's way.
