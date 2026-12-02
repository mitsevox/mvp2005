# Runner base comparison at 0x802676C0

The function looks at active runner slots and returns true if a movement record's base word equals the base supplied by the player's helper.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Bounded for loop with direct integer equality and early break | 68.71% objdiff. GCC emitted a pretested layout and normalized the result through arithmetic. |
| Fixed-start do-while with a named base sample | 94.86% objdiff, 91.4% normalized instructions. Loop, player loads and call agree. The equality still uses XOR and carry operations where the target reads CR7 and tests the result. |

The original remains linked through the NonMatching runner unit.
