# cRunnerBaseOptions::ApplyThrowReceiver (0x80269288)

Rules out the bases a throw would beat the runner to. The target works out the address of the option once,
as the object plus 28 times the index, and reads and writes the option's first two words at +0x4 and +0x8 of
it. The compiled code does the same, and stores the `mEnabled` it has just tested as the 1 of `beaten`, which
takes one more saved register.

The percentages are from trial.py, except the objdiff figures.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The first two words in a struct of their own, tested with `IsEnabled` | 94.381580% objdiff; 59.6%, 75 instructions against 76. |
| The same with `mEnabled == 1` | 76.0%, 74 instructions. |
| The same with the test and the throw in an inline of their own | 70.1%, 78 instructions; with an early return 76.3%, 76 instructions. |
| The same with `IsThrowSlower(...) == true` | 82.1%, 75 instructions, but the target tests the result against 0. |
| Indexed options and a `Set` of the option itself | 92.5921% objdiff; 76.0%, 74 instructions against 76. |
| `mEnabled` and `mState` stored one by one | 59.6%, 75 instructions. |
| A pointer to the option | 50.7%, 70 instructions. |
| `IsEnabled(i)` and `Disable(i, state)` on the options object, over `Set` | 76.0%, 74 instructions, the same code as the first row. |
| `Get(i)` returning the option by pointer or by reference | 53.7%, 73 instructions. |
| Without the `beaten` array | 58.9%, 70 instructions. |

The first form is kept.
