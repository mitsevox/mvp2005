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
