# StartBallInPlay at 0x8017B83C

**In the source: a labelled fake match, identical.** A bool in a `do { } while (0)` between the storing
of the code and the call for the runners, which nothing reads. EA's own form is still wanted.

In every plain form one pair of instructions is in the other order: the target stores the code at +0x41C
of the manager and then compares it with 12, at 0x8017B870 and 0x8017B874, and the plain forms compare first. Everything
else agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Code stored after the ball in play notice, one switch for the watches and one for the events | 86 / 86 | 98.8% |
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

The bool is identical whether it tests for 12, for 12 or 15, for 12, 15 or 16, or for 12 or 14 and up.
That is what an emptied message with a condition would leave, and nothing shows what it tested. An
emptied message without a condition, or behind an `if` or in a `switch`, changes nothing (98.8%), and
neither does the test after the call for the runners.
