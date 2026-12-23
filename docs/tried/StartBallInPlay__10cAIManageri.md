# StartBallInPlay at 0x8017B83C

One pair of instructions is in the other order: the target stores the code at +0x41C of the
manager and then compares it with 12, at 0x8017B860, and ours compares first. Everything else
agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Code stored after the ball in play notice, one switch for the watches and one for the events (in the source) | 86 / 86 | 98.8% |
| Code stored after the runners are told | 86 / 86 | 98.8% |
| Scene kept in a local | 86 / 86 | 98.8% |
| First switch with an empty default case | 86 / 86 | 98.8% |
| The two stores after the notice the other way round | 86 / 86 | 94.2% |
| First switch as an if chain | 84 / 86 | 78.8% |
| Catcher from `GetPlayer(kSlotCatcher)` | 87 / 86 | 75.1% |
| Code passed on from `mCatchCode` | 86 / 86 | 73.3% |
| Code stored before the notice | 86 / 86 | 68.6% |
| `code == 12` kept in a flag | 87 / 86 | 48.6% |
| Both switches on `mCatchCode` | 85 / 86 | 40.9% |

`ai_all.cpp` remains `NonMatching` and links the original code.
