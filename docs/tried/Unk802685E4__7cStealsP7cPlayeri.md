# Steal base update at 0x802685E4

While a steal is active, the function restores the baserunner's movement scale to one and records the destination base. It ignores batter-runner slot 9.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Pass the scale directly, as ResetRunner does | 92.72% objdiff, 27 instructions against 29. Direct passage omits the extra floating stack store. |
| Initialize a named scale local and pass it | 93.10% objdiff, 96.6% normalized instructions. GCC stores and reloads the scale, while retail copies the register and stores without a reload. |

The direct call is retained. The original remains linked through the NonMatching runner unit.
