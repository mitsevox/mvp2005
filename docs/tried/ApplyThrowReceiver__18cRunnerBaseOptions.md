# cRunnerBaseOptions::ApplyThrowReceiver (0x80269288)

Rules out the bases a throw would beat the runner to. Exact since 2026-12-27 through one labelled fake match,
the test of `mEnabled` written one up. EA's own form is still open. The target compares `mEnabled` with 1,
an option that is closed goes straight to the next, and `beaten` gets a 1 that is loaded for it. A plain test
for 1 stores the `mEnabled` it has just tested as that 1, which takes one more saved register.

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
| The same with `GetEnabled() - 1 == 0` | 59.6%, 75 instructions. |
| The same with `GetEnabled() + 1 == 2` (used, `// FAKEMATCH:`), or `-GetEnabled() == -1` | Identical, 76 instructions. |
| The same with `mEnabled + 1` in an int, compared with 2 | 67.5%, 75 instructions. |

About 5,000 more forms, made by a script from the lines above, a pointer or a reference to the option, locals of
several types and empty loops, gave none that is plain and identical.
