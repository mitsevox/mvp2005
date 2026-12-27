# cLivePlayAI::UpdateRunnerWatchNearBase (0x801F33BC, GV4E69-rev0)

Exact since 2026-12-27 through one labelled fake match: a `bool` worked out from the first search's result, which nothing
reads. EA's own form is still open. The best form without it gives the target's 140 instructions, and one pair stands the
other way round: the target takes the address of the -1 (0x801F3430) before it loads the scene's holder for the first
search, and that form after it. `tools/match/trial.py` measured the forms below on 2026-12-26, without the `bool`.

| Form | Measurement |
| --- | --- |
| `chance` declared at the top, `first` as a local that nothing reads, `samples` a reference, `tracked` a bool | 140 instructions, 99.3% alike |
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

The scheduler's own notes show why (2026-12-27). Both instructions have the same priority, and GCC takes the one that
more instructions of the same stretch of code wait for. The load is ahead only because an address behind the call uses
its register again. So in the target the stretch probably ends at the call, as it does when a label stands there for a
branch that goes away after the instructions are put in order. Tests behind the call whose result nothing reads, all with `chance` declared where it
is set:

| Form behind the first search | Measurement |
| --- | --- |
| `bool caughtHere = first.IsSet() && first.mBase == base;` | identical (used, `// FAKEMATCH:`) |
| The second test on the event's slot and the runner's | identical |
| The second test on the event's slot and the fielder's, on its time, or on `base` alone | identical |
| `first.IsSet()` alone | 140 instructions, 92.1% alike |
| `first.IsSet() && IsDivingOrSlidingCatch(&first, 0)` | 151 instructions, 81.8% alike |

So EA's code likely tested two things there, the first of them about the catch it had just found. This is read off our
own forms, and nothing shows what the second one was.
