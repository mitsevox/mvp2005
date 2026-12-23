# WouldMakeRoster (0x8055F104)

Fills the clubs of an organization on paper and looks for one player in them. All 295 instructions are there.
In the first of its two loops our compiler takes the address of the end of `teams` out of the loop and keeps it
in a saved register, and the target works it out in each round, as both do in the second loop. That moves the
saved registers by one. The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The committed form | 98.7% objdiff; 91.9%, 295 instructions. |
| A pointer to `teamPlayers` for both calls | 95.9%, 295 instructions. The end is worked out in the loop, but the count and the values are read through the pointer, where the target reads the list itself. |
| `teamPlayers.Rewind()` at the end of the first loop | 91.0%, 296 instructions. The end is worked out in the loop, and there is one store too many. |
| `players.SetFilled()` at the end of the first loop | 81.6%, 296 instructions. |
| The players added by a loop of its own | 78.7%, 297 instructions. |
| A local for the club | 75.8%, 296 instructions. |
| `*(teams + i)` | 83.9%, 296 instructions. |
| `i <= kTeamLevelA`, an index for each loop, or a while loop | 91.9%, 295 instructions. |
| An unsigned `i` | 91.5%, 295 instructions. |
| `depths` by a conditional expression | 91.9%, 295 instructions. |
| The place compared with -1 the other way round | 89.5%, 295 instructions. |

The compiler moves such an address when the loop is short: the first has 67 instructions at that point and the
second 72. The first form is kept.
