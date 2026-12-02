# IsStateOneOrTwo at 0x80254964

The runner tests the +0x44 state for values 1 or 2 before it starts or updates a
watch. The target tests each value for equality. In the kept switch the compiler
optimizes the two adjacent cases to signed range checks.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Two explicit early returns of one | 9 / 8 | 23.5% |
| Combined case labels with an early return | 8 / 8 | 37.5% |
| Direct compound equality or assignment of its true result | 6 / 8 | 28.6% |
| Combined cases assigning the active result before the shared return | 8 / 8 | 62.5% |

The last form is in the source. The whole-unit objdiff report measures it at
91.625%. `player_all.cpp` remains `NonMatching` and links the original code.
