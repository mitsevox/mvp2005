# CheckInfieldFly at 0x801BA2B0

One pair of instructions is in the other order: before the call that finds the top of the flight, the
target loads the event code into r4 and then copies the zero into f1, and ours does it the other
way round.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Top of the flight in a local, time compared with it (in the source) | 126 / 126 | 99.2% |
| `peak <= ball->mFlightTime` | 126 / 126 | 97.6% |
| Height of the landing point as the start time | 126 / 126 | 94.4% |
| Start time in a local | 127 / 126 | 91.7% |
| One condition for all the ways to miss | 124 / 126 | 89.6% |
| 1.4 written in the test | 123 / 126 | 78.7% |
| No local for the top of the flight | 124 / 126 | 78.4% |

`ai_all.cpp` remains `NonMatching` and links the original code.
