# cDraftPool::Fill (0x8055B260)

Takes players out of the database until there is room for the new ones of the draft. One thing is
left: the target compares `isPitcher` with 0 twice, before and after the player is taken out, and the
compiled form compares once and keeps the condition register (`mfcr`, then `mtcrf`). The registers
that the extra variable moves are the rest of the difference.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `int isPitcher`, set in an if and tested as it is both times. | 99.2% objdiff; 90.7%, 276 instructions of 275. |
| `bool isPitcher`, also with `!= false` on one test; `unsigned char isPitcher`; `!= 0` or `> 0` on one test; the first test nested | 90.7%, 276 instructions. |
| `isPitcher` set by its comparison | 93.6%, 276 instructions. |
| `isOldOnly` set by its comparison | 93.5%, 275 instructions. |
| The position compared again in the first test | 90.9%, 277 instructions. |
| `isPitcher == 1`, or `== true` with a bool, on one of the tests | 99.3%, 275 instructions; that test then compares with 1. |
| `!isPitcher` first, or a switch, for the two counts | 89.7%, 276 instructions. |
| The sum of the pitchers and the hitters the other way round | 90.0%, 276 instructions. |
| `i` set to 0 in its first loop | 74.0%, 276 instructions. |
| An index for each loop | 73.7%, 276 instructions. |
| An inline function that takes an `int` or a `bool` and counts the player | 90.1% to 90.7%; with an `unsigned char` 100%, but TakeFrom, which counts in the same way, then has 92 instructions of 95 (62.0%). |
| `(unsigned char)` on the second test | 100%, but nothing gives the cast a reason. |

The first form is kept.
