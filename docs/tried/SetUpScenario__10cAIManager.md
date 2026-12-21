# SetUpScenario at 0x8017C068

The target keeps the offset into `sides` in r27 and the count of sides left in r26; ours has
the two the other way round. It also reads the two stamina values through a pointer to the first,
where ours reads each from the settings.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Indexed loop over `sides`, one `i` for both inner loops (in the source) | 111 / 112 | 91.5% |
| A pointer that walks over `sides` and a count down from 2 | 110 / 112 | 92.8% |
| A pointer that walks over `sides` to its end | 114 / 112 | 62.8% |
| `i` declared in each inner loop | 111 / 112 | 82.5% |
| `which` declared before `sides` | 111 / 112 | 91.5% |
| Stamina through a local pointer | 111 / 112 | 91.5% |
| Stamina read as `mScenarioPitcherStamina[n]` | 111 / 112 | 91.5% |
| Pitchers and stamina filled in a loop over the sides | 117 / 112 | 76.9% |
| Setup read again from the scene for the last store | 114 / 112 | 78.8% |

The walking pointer scores a little higher and still has the registers the other way round, so the
indexed loop stays. `ai_all.cpp` remains `NonMatching` and links the original code.
