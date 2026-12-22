# cRunnerAIPrivate::ChooseCloserBase (0x802607CC)

Picks the base for a runner caught between two. The target tests `fromFree` once and branches on it twice
in a row in the second early return, and the compiled code branches once. Everything else is the same.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Two early returns on `toFree` and `fromFree`, then the distances, with `fromDistance < holderFromDistance \|\| fromDistance < toDistance`. | 97.925930% objdiff; 58.0%, 134 instructions of 135. |
| The last choice as one condition, `toDistance >= holderToDistance && (...)` | 86.2%, 134 instructions of 135. |
| The two halves of the `\|\|` as an if and an else if | 75.1%, 134 instructions of 135. |
| The second half as `toDistance > fromDistance` | 57.2%, 134 instructions of 135. |
| The choice in an else block of its own | 58.0%, 134 instructions of 135. |
| The opposite test with `&&` | 61.5%, 135 instructions. |
| The base in a local, stored once | 65.2%, 138 instructions of 135. |
| `to` stored first | 54.4%, 137 instructions of 135. |
| The choice without a fielder as a conditional | 56.2%, 139 instructions of 135. |
| That choice with the opposite test | 59.7%, 133 instructions of 135. |
| `fromFree && !toFree`, then `!fromFree && toFree` | 57.7%, 132 instructions of 135. |
| Both tests inside `if (!toFree \|\| !fromFree)` | 74.1%, 135 instructions. |
| Each test as two nested ifs | 74.8%, 135 instructions. |
| The second test as `!fromFree && toFree` | 96.814810% objdiff; 74.8%, 135 instructions. |
| The second test with a sum or a comparison of the flags in it, thirteen forms | 58.0% to 74.8%, 134 to 137 instructions. |
| One condition for both and the base picked inside, seven conditions with three picks each | 54.7% to 65.7%, 130 to 138 instructions. |
| Either test through an inline of the two flags | 68.9% at best, 138 instructions of 135. |

The target tests `fromFree` twice in a row before it takes the base ahead. None of these forms does.
The first form is kept.
