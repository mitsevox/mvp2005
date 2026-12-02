# GetPitchGroup__Fi at 0x8024F54C

The two nonzero groups cover pitch codes 1 through 3 and 10 through 14, and codes 4 through 7. Codes 8, 9 and 15 select zero, the same result as the initial default. ProDG's signed switch tree handles the adjacent intervals in a different order.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Switch grouping the pitch codes by result, with a zero default | 87.85% |

`player_all.cpp` remains `NonMatching` and links the original code.
