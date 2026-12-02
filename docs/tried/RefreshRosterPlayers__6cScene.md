# Refresh roster player roles

`GV4E69-rev0`, 0x801A4674, the existing `ai_all` SN GCC 2.95 profile.

The retained source walks the two sides and each side's saved roster count. It measures
**51.589745%** with objdiff. The target uses the same calls and roster-array access, with a
stack-resident side index and an increment guarded by the upper side value. The underlying
source representation of the side index remains unresolved.

| Source form | Compiled instructions | Trial similarity |
| --- | ---: | ---: |
| Nested counted loops | 32 | 45.1% |
| Outer do/while loop | 32 | 45.1% |
| Cache the selected side's array before walking it | 30 | 34.8% |

The target has 39 instructions. Trial percentages compare normalized instructions with
`tools/match/trial.py`.
