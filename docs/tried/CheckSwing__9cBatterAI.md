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
| `ChangeB(mSwing.mUnkAC ? 2 : 3)` | 73.1%, 70 of 75 |
| An action local declared before or after `first` | 86.7% |
| The walk started from the second action | 82.7% |

The four sister functions that queue an action and then the stance (`FinishSwing`, `CheckForStep`,
`AbortBunt`, `StartSwing`) match with the same calls, so the inlines are not in doubt.
