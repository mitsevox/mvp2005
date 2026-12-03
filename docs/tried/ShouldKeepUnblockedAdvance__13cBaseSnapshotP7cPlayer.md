# Snapshot advance at 0x8025CD18

The snapshot keeps an advance when the next base has no other runner and the
batter mode, runner slot, ball state and destination pass the retail checks.

| C++ form | GV4E69-rev0 objdiff |
| --- | --- |
| Combined slot predicate with a shared final return | 86.937500%. The compiler combines the slot tests and uses an early saved register for the default result. |
| Switch on the eligible slots with the result initialized after reading the batter mode | 95.729164%. The compare direction and condition-register extraction still differ. |

The second form stays in the comparison-only runner object.
