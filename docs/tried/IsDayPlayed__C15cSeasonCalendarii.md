# cSeasonCalendar::IsDayPlayed (0x8056AB84)

Whether the last game of a day has been played. Every instruction is there in order. The target keeps
the table manager in r28 and the first game in r27, the kept form the other way round.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The manager in a local at the top. | 99.375% objdiff; 87.5%, 48 instructions of 48. |
| The manager between the two calls, or `last` declared before `first` | 87.5%, 48 instructions. |
| The manager after the two calls | 70.8%, 48 instructions. |
| The global used directly | 56.8%, 47 instructions. |
| The manager as a reference or a const pointer | 87.5%, 48 instructions. |
| `first`, or both, signed | 87.5%, 48 instructions. |
| A `for (;;)` with a break, or the decrement in the test | 87.5%, 48 instructions. |
| A separate variable for the walk back | 87.5%, 48 instructions; 81.2% when it is used to the end. |
| An early return for a day with no games | 72.9%, 48 instructions. |
| The played test in an inline helper | 74.0%, 52 instructions. |
| `last-- == first` | 72.2%, 49 instructions. |

The first form is kept.
