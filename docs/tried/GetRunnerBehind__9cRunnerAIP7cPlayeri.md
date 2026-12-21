# Runner behind lookup at 0x80257BD0

The public lookup starts at the preceding scene slot. When fallback is allowed, the lookup descends through scene slots and checks whether their players qualify. It also checks whether a slot-9 result is eligible in either mode.

| C++ form | GV4E69-rev0 result |
| --- | --- |
| Guarded slot read and bounded search | 40 of 60 normalized instructions agree. The compiler places the load after the guard and rotates the fallback differently. |
| Explicit loop exit on a qualifying player | The same 40 of 60 instructions agree. |
| Load the slot before the null guard | 44 of 60 instructions agree. This would dereference a missing player before the guard and is not used. |

The guarded search stays in the NonMatching runner unit.

Exact (100% objdiff) with the slot loaded before the null guard, as the target does at the first instruction, and the lookup inside the range test with the break in the else.
Testing the range first and breaking before the lookup gives 73.3% in trial.py. So the load before the guard is in the retail code, and the first table's objection to it no longer holds.
