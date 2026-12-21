# Runner control release at 0x8025739C

With an assigned controller, the movement and ball checks decide when the runner leaves the active list. The next leading runner then takes over an affected selection.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Group the movement and ball guards before removing the runner | 96.59574% objdiff. The compiler keeps the movement-state word across the non-releasing ball path. Retail loads it again. |
| Access the second movement-state test through cPlayer | 39 of 47 normalized instructions. This restores the second load at the full player offset and changes temporary register allocation. |

The grouped guard stays in the NonMatching runner unit.

Exact (100% objdiff) with the inline `IsOut` on the runner part and `HasScored` through the player. Comparing the member directly gives 66.7% in trial.py.
