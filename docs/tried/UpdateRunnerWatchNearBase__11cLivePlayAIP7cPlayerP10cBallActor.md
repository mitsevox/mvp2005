# cLivePlayAI::UpdateRunnerWatchNearBase (0x801F33BC, GV4E69-rev0)

The source gives the target's 140 instructions. Two registers are swapped, r27 and r28: the target keeps the base in r27
and the runner's chance in r28. The address of the -1 also stands before the load of the scene's holder for the first
search, and after it in ours. `tools/match/trial.py` measured the forms below on 2026-12-25.

| Form | Measurement |
| --- | --- |
| `first` as a local that nothing reads, `samples` a reference, `tracked` a bool (in the source) | 140 instructions, 92.1% alike (98.21% objdiff) |
| The first search as a bare call | 141 instructions, 72.6% alike |
| The first search left out | 132 instructions, 54.4% alike |
| `mScene->mSamples` each time | 144 instructions, 69.0% alike |
| The thrower from the scene's ball | 141 instructions, 77.6% alike |
| `tracked` as an int | 140 instructions, 92.1% alike |
| `tracked` in the call | 142 instructions, 89.4% alike |
| `MatchesRunnerBaseTest` without `== 1` | 141 instructions, 90.4% alike |
| `mForced` without `== 1` | 140 instructions, 90.7% alike |
| `wild` in the test | 145 instructions, 82.8% alike |
| `distance` without its 0 | 137 instructions, 79.4% alike |
