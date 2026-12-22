# JudgeLocation at 0x801BBC9C

One pair of loads is in the other order: for the right edge of the strike zone the target loads the
edge and then the pitch, and ours loads the pitch first.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Pitch on the left of all four tests (in the source) | 142 / 142 | 99.3% |
| Right edge on the left of its test | 142 / 142 | 98.6% |
| Edges on the left of all four tests | 142 / 142 | 94.4% |
| Four tests for a pitch outside the zone | 143 / 142 | 82.1% |
| Strike worked out in a local first | 140 / 142 | 76.6% |
| Target as a reference | 146 / 142 | 74.3% |

`ai_all.cpp` remains `NonMatching` and links the original code.
