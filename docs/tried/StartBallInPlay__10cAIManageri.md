# StartBallInPlay at 0x8017B83C

One pair of instructions is in the other order: the target compares the code with 12 at
0x8017B860 before it stores the code at +0x41C of the manager, and ours stores first.
Everything else agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Code stored after the ball in play notice, one switch for the watches and one for the events (in the source) | 86 / 86 | 98.8% |
| Code stored after the runners are told | 86 / 86 | 98.8% |
| Code stored before the notice | 86 / 86 | 68.6% |
| First switch as an if chain | 84 / 86 | 78.8% |
| `code == 12` kept in a flag | 87 / 86 | 48.6% |
| Both switches on `mCatchCode` | 85 / 86 | 40.9% |

`ai_all.cpp` remains `NonMatching` and links the original code.
