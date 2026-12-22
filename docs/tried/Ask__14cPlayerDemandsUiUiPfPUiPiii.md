# cPlayerDemands::Ask (0x80563F3C)

Works out what a player asks of a team. Every instruction is there; where the salary is limited, the
target stores the lowest salary (`stfs f1,8(r31)`) and the copy of the salary (`stfs f0,48(r1)`) later
than the compiled form does.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `Min(Max(mSalary, GetLowestThousands()), manager->GetSalary((int)highest))` | 99.55% objdiff; 99.6%, 472 instructions of 472. |
| The arguments of `Max` the other way round | 99.4%, 472 instructions. |
| The arguments of `Min` the other way round | 97.2%, 472 instructions. |
| `Max(Min(...), ...)` | 96.4%, 472 instructions. |
| `Max` and `Min` in two statements | 82.2%, 474 instructions. |
| The lowest value in a variable beside `highest` | 90.9%, 474 instructions. |
| `highest` worked out in the call, or 255 passed | 81.3%, 465 instructions. |
| The three numbers of years stored one by one | 70.9%, 470 instructions. |

The first form is kept.
