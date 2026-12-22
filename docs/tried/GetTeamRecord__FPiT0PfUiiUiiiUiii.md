# GetTeamRecord (0x8057C0B8)

A team's wins, losses and share of wins over the games that fit. Every instruction is there; the moves of
the parameters to their registers and the loads from the stack come in another order.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The parameter `game` walks through the games. | 94.831459% objdiff; 93.3%, 89 instructions of 89. |
| A local copy of `game` walks, signed or unsigned | 94.4%, 89 instructions. |
| A local copy of `count` | 93.3%, 89 instructions. |
| A local for the season | 93.3%, 89 instructions; 88.8% when it comes first. |
| The calendar before the three stores | 78.7%, 89 instructions. |
| `*wins = *losses = 0` | 84.3%, 89 instructions. |
| A `for` with the count, or a `for (;;)` with a break | 93.3%, 89 instructions. |
| A local for the game found | 83.1%, 89 instructions. |
| The calendar read at each use | 75.3%, 89 instructions. |

The first form is kept: the copy of the parameter has no use of its own.
