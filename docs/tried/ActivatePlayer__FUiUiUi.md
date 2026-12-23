# ActivatePlayer (0x80560314)

Brings a player back from a disabled list and makes room for him. All 199 instructions are there. The
list of the arguments and the position of the player have each other's registers (r22 and r23).
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `position` declared after the sort, an index for each loop | 99.8% objdiff; 97.0%, 199 instructions of 199. |
| `position` with a first value of 0, `const`, or an `unsigned int` | 97.0%, 199 instructions. |
| `position` read before the list is made | 91.5%, 199 instructions. |
| `position` read at the top of the function | 82.2%, 200 instructions. |
| One index for the two loops | 84.4%, 199 instructions. |
| The lowest rating or the player's own declared first | 93.0% to 95.5%, 199 instructions. |
| `worst` declared first, last, or as an `int` | 97.0%, 199 instructions. |
| The comparison of the positions the other way round, or with a local for the other position | 97.0%, 199 instructions. |
| The two tests nested | 97.0%, 199 instructions. |
| `isPlaced == 0`, a second variable for the club, no variable for the organization | 97.0%, 199 instructions. |
| The injury and its days declared at the top | 84.0%, 201 instructions. |

The first form is kept.
