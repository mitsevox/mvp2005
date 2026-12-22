# cBatterAI::CheckSwing (0x801CF304)

Puts the batter back in the stance after a held-up swing. **Committed: 99.2% (objdiff), 86.7% by
`trial.py`.** All 75 instructions are there in the target's order. Two registers are swapped: the
target keeps the first action in r30 and the second action, then its stance goal, in r29. Ours has
them the other way round.

| Form | trial.py |
| --- | --- |
| As committed: `first`, then `first->mNext->StartStand()` | 86.7%, 75 of 75 |
| `first = action = ...`, then `action->mNext->StartStand()` | 86.7%, 75 of 75 |
| `first = action = ...; action = action->mNext;`, the walk `StartSwing` and `CheckForStep` use | 87.4%, 76 of 75 |
| `action = first->mNext` in a local | 86.7%, 75 of 75 |
| The swing goal in a local | 86.7%, 75 of 75 |
| Two early returns in place of one | 86.7%, 75 of 75 |
| The ball in a local | 86.7%, 75 of 75 |
| `ChangeKind(mSwing.mBrokeStrikePlane ? 2 : 3)` | 73.1%, 70 of 75 |
| An action local declared before or after `first` | 86.7% |
| The walk started from the second action | 82.7% |
| About 320 mixes of the walk, locals for each goal and chained calls | 86.7% at 75 instructions, 87.4% at 76, none better |
| The stance as a shared inline taking the action by value, by reference or with the AI | no better |

In the compiler's register dump the first action (6 uses over 22 instructions) loses its place to
the second action's web (7 uses over 15). It would take two more uses of the first to win.

The four sister functions that queue an action and then the stance (`FinishSwing`, `CheckForStep`,
`AbortBunt`, `StartSwing`) match with the same calls, so the inlines are not in doubt.
