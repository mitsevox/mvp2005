# IsModeB0CInRange at 0x80249D44

The runner transition at 0x8025EF10 tests whether the player's +0xB0C mode is in the
inclusive range 1 through 6. The kept source produces the same result. The target
uses a signed compare with 1 followed by `bltlr`. The compiler emits the equivalent
compare with 0 followed by `blelr`.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Compound range test returned directly or assigned to the default result | 6 / 8 | 28.6% |
| Two early returns of zero | 10 / 8 | 44.4% |
| Nested range test with early return of one | 8 / 8 | 37.5% |
| Default inactive result, return above the upper bound, then test the lower bound | 8 / 8 | 75.0% |

The last form is in the source. The whole-unit objdiff report measures it at
99.25%. `player_all.cpp` remains `NonMatching` and links the original code.
