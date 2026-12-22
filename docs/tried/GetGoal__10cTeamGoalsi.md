# cTeamGoals::GetGoal (0x8054F748)

Makes the goals of a club again up to the place that is asked for. Every instruction is there; only
the two that clear the count of tries and the number added to the seed are exchanged, one before and
one after the call of GetTier.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `salt`, the tier, `tries`, then `i`. | 99.899% objdiff; 98.0%, 99 instructions of 99. |
| All three after the tier or before it, `salt` first; `i` first of all; or `salt` unsigned | 98.0%, 99 instructions. |
| `tries` before `salt`, both before the tier, both after it, or one on each side | 94.9%, 99 instructions. |
| `i` before the tier, and `tries` after it | 97.0%, 99 instructions. |
| `tries` as an int | 97.0%, 99 instructions. |
| `++salt` before `++tries` | 97.0%, 99 instructions; 96.0% with `tries` declared first. |
| Both added in the head of a `for` | 98.0%, 99 instructions. |
| `tries++ > 50` | 84.4%, 100 instructions. |
| One variable for both | 62.2%, 97 instructions. |
| The tuning file looked up right after the tier | 72.1%, 98 instructions. |

The first form is kept.
