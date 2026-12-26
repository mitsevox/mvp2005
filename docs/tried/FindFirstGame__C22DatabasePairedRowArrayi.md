# DatabasePairedRowArray::FindFirstGame (0x8052C390)

The first game of a day, found by halving the schedule. The kept form has every instruction in order.
Its one difference is the test after the loop: the target has `cmpw r0,r4`, the day first, and the kept
form `cmpw r4,r0`. The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `day == found` after the loop. | 99.846153% objdiff; 98.5%, 65 instructions of 65. |
| `found == day`: the compiler reuses the compare of the loop | 88.4%, 64 instructions. |
| `int gameDay = GetDay(middle); found = gameDay;` in the loop, `gameDay` in its tests, `found == day` after it | 100%, but the copy has no meaning, so it is a fake match and is not used. |
| `int gameDay = found = GetDay(middle);` | 88.4%, 64 instructions. |
| `found` first, `gameDay` copied from it | 88.4%, 64 instructions. |
| `GetDay(middle) == day` after the loop | 85.0%, 62 instructions. |
| `found` unsigned | 98.5%, 65 instructions: the test after the loop is `cmplw`. |
| `found == day` tested in the loop condition | 79.4%, 66 instructions. |
| A flag for the day found | 86.4%, 67 instructions, or 77.6%, 69, when set where the loop ends. |
| `found != day` with -1 in the row variable | 86.6%, 62 instructions. |
| `half > 0` with the end of the search in the else | 83.1%, 65 instructions. |
| The same, with the tests on the first and last day around the rest | 83.7%, 64 instructions. |
| The walk back with a return in the loop | 36.2%, 62 instructions. |
| The walk back in an inline helper | at most 66.7%, 61 instructions. |

The first form is kept.
