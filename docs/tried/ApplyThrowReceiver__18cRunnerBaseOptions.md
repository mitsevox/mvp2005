# cRunnerBaseOptions::ApplyThrowReceiver (0x80269288)

Rules out the bases a throw would beat the runner to. The target works out the address of the option once,
as the object plus 28 times the index, and reads and writes the option's first two words at +0x4 and +0x8 of
it. It loads a new 1 for `beaten`, and an option that is closed already goes straight to the next. The compiled
code does the first two, but clears `slower` for a closed option and tests it. Without `slower` it goes straight
on, but stores the `mEnabled` it has just tested as the 1, which takes one more saved register.

The percentages are from trial.py, except the objdiff figures.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `slower` false, set from `IsThrowSlower` for an open option, then tested | 96.513160% objdiff; 85.5%, 76 instructions of 76. |
| The same without the first value | 86.8%, 76 instructions, but it reads a value never set. |
| The same with an else that clears it, or as a conditional | 77.6%, 76 instructions. |
| The same from `IsEnabled() &&` | 71.4%, 78 instructions. |
| Both tests in one condition | 94.381580% objdiff; 59.6%, 75 instructions against 76. |
| The same with a `continue` for each, a bool for the first, or a switch on `mEnabled` | 59.6%, 75 instructions; the switch 76.0%, 74. |
| Both in one condition, the first as `mEnabled == 1` | 76.0%, 74 instructions. |
| Both in one condition, with the test and the throw in an inline of their own | 70.1%, 78 instructions; with an early return 76.3%, 76 instructions. |
| Both in one condition, the second as `IsThrowSlower(...) == true` | 82.1%, 75 instructions, but the target tests the result against 0. |
| Indexed options and a `Set` of the option itself | 92.5921% objdiff; 76.0%, 74 instructions against 76. |
| `mEnabled` and `mState` stored one by one | 59.6%, 75 instructions. |
| A pointer to the option | 50.7%, 70 instructions. |
| `IsEnabled(i)` and `Disable(i, state)` on the options object, over `Set` | 76.0%, 74 instructions, as the `Set` of the option gives. |
| `Get(i)` returning the option by pointer or by reference | 53.7%, 73 instructions. |
| Without the `beaten` array | 58.9%, 70 instructions. |
| Both in one condition, the first as `GetEnabled()` | 97.4%, 76 instructions; only the test of `mEnabled` differs, against 0 where the target has 1. |
| The same with `GetEnabled() == 1` | 59.6%, 75 instructions. |

The first form is kept, as it makes the target's test of `mEnabled`.
