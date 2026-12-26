# cLivePlayAI::UpdateRunnerWatchNearBase (0x801F33BC, GV4E69-rev0)

The source gives the target's 140 instructions, and one pair stands the other way round: the target takes the address of
the -1 (0x801F3430) before it loads the scene's holder for the first search, and ours after it. `tools/match/trial.py`
measured the forms below on 2026-12-26.

| Form | Measurement |
| --- | --- |
| `chance` declared at the top, `first` as a local that nothing reads, `samples` a reference, `tracked` a bool (in the source) | 140 instructions, 99.3% alike |
| `chance` declared where it is set | 140 instructions, 92.1% alike, with r27 and r28 swapped |
| `base` declared at the top, before `chance` | 140 instructions, 92.1% alike |
| The first search as a bare call | 141 instructions, 72.6% alike |
| The first search left out | 132 instructions, 54.4% alike |
| `mScene->mSamples` each time | 144 instructions, 69.0% alike |
| The thrower from the scene's ball | 141 instructions, 77.6% alike |
| `tracked` as an int | 140 instructions, 99.3% alike |
| `tracked` in the call | 142 instructions, 89.4% alike |
| `MatchesRunnerBaseTest` without `== 1` | 141 instructions, 90.4% alike |
| `mForced` without `== 1` | 140 instructions, 97.9% alike |
| `wild` in the test | 145 instructions, 82.8% alike |
| `distance` without its 0 | 137 instructions, 86.6% alike |

The scheduler's own notes say that the target loads the holder one cycle later, as it does when a copy of a register
stands before the load and goes away afterwards. No inline or local that leaves such a copy has been found.
