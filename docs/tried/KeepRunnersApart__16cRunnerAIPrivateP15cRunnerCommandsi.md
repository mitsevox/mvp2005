# cRunnerAIPrivate::KeepRunnersApart (0x80264378)

Stops two runners between the same bases from running into each other. In the last test of the runner
behind, the target works out the address of their movement part again, and the compiled code uses the one
it has.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| One reference to each movement part. | 99.375000% objdiff; 93.0%, 191 instructions of 192. |
| `behind->IsStaying()` in the last test | 93.0%, 191 instructions of 192. |
| A second reference for the last test | 93.0%, 191 instructions of 192. |
| `behind->mInt30 == behind->mTargetBase` | 93.0%, 191 instructions of 192. |
| `behind->GetInt30() == behind->GetTargetBase()` | 93.0%, 191 instructions of 192. |
| No reference to the part behind in either test | 71.2%, 193 instructions of 192. |
| The gap between the two in a local | 64.0%, 189 instructions of 192. |

The first form is kept.
