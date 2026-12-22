# cTradeTeam::GetPlayerValue (0x8057D62C)

What a player is worth to a team that trades. Every instruction is there in order. Two float registers are
exchanged in one sum, the salary base and the 255 it adds to: the target has the base in f13 and the 255 in f11.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `mSalaryBase + mSalaryStep * 255.0f` in the division. | 99.834710% objdiff; 92.6%, 121 instructions of 121. |
| The sum or the product the other way round, or both | 92.6%, 121 instructions. |
| The manager in a local, first or before the salary | 92.6%, 121 instructions. |
| The sum in a local | 10.5%, 126 instructions. |
| The sum in an inline helper | 92.6%, 121 instructions; 13.0%, 126, when the helper takes the 255 as a float. |
| Without the fifth value, `other`, which nothing reads | 31.1%, 123 instructions. |
| The fifth value times its weight in the last sum | 55.9%, 126 instructions. |
| A reference to the player | 35.1%, 118 instructions. |
| The weights before the values in the last sum | 86.0%, 121 instructions. |
| The salary before the age in the last sum | 89.3%, 121 instructions. |

The first form is kept.
