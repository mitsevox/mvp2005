# Fielding estimate cache at 0x80266D70

The query returns the default when the fielding check is disabled. On a cache miss it clamps the computed estimate against zero, marks the entry as ready and returns the cached time.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Const zero minimum with the existing max macro | 86.61364% objdiff. The compiler saves a float register and creates a 40-byte frame in place of the target's 32 bytes. |
| Local float minimum and explicit comparison | 90.795456% objdiff, 41 of 44 normalized instructions. The stack frame and the clamp agree. Scheduling around indexed stores differs. |

The explicit comparison stays in the NonMatching runner unit.

Exact (100% objdiff) with an inline `Max(0.0f, estimate)`.
