# cTradeTeam::GetPlayerValue (0x8057D62C)

What a player is worth to a team that trades. Every instruction is there in order. Two float registers are
exchanged in one sum, the salary base and the 255 it adds to: the target has the base in f13 and the 255 in f11.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `mSalaryBase + mSalaryStep * 255.0f` in the division. | 99.834710% objdiff; 97.5%, 121 instructions of 121. |
| The sum or the product the other way round, or both | 97.5%, 121 instructions. |
| The manager in a local, first or before the salary | 97.5%, 121 instructions. |
| The sum in a local | 10.5%, 126 instructions. |
| The sum in an inline helper | 92.6%, 121 instructions; 11.3%, 126, when the helper takes the 255 as a float. |
| Without the fifth value, `other`, which nothing reads | 31.1%, 123 instructions. |
| The fifth value times its weight in the last sum | 60.7%, 126 instructions. |
| A reference to the player | 35.1%, 118 instructions. |
| The weights before the values in the last sum | 90.9%, 121 instructions. |
| The salary before the age in the last sum | 94.2%, 121 instructions. |
| Every local `const` | 97.5%, 121 instructions. |
| The grade before the salary | 89.3%, 121 instructions. |
| An empty `do { } while (0)`, as a removed debug macro leaves one, before the first line | 40.5%, 126 instructions; no place in the function gives more than 97.5%. |

The scheduler takes the load of the base first, because the load of the 255 waits for the `lis` it needs. All 14,400
orders of the statements and of the terms of the last sum give the same or less. The first form is kept.
