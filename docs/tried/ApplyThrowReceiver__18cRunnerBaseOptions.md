# cRunnerBaseOptions::ApplyThrowReceiver (0x80269288)

Rules out the bases a throw would beat the runner to. The target works out the address of the option once,
as the object plus 28 times the index, and reads and writes the option's first two words at +0x4 and +0x8 of
it. The compiled code indexes from the option array instead, and stores the `mEnabled` it has just tested as the 1 of `beaten`.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Indexed options and `Option::Set` | 92.5921% objdiff; 76.0%, 74 instructions against 76. |
| `mEnabled` and `mState` stored one by one | 59.6%, 75 instructions. |
| A pointer to the option | 50.7%, 70 instructions. |
| `IsEnabled(i)` and `Disable(i, state)` on the options object, over `Set` | 76.0%, 74 instructions, the same code as the first row. |
| `Get(i)` returning the option by pointer or by reference | 53.7%, 73 instructions. |
| Without the `beaten` array | 58.9%, 70 instructions. |

The first form is kept.
