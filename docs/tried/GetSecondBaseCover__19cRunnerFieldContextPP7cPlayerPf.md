# cRunnerFieldContext::GetSecondBaseCover (0x80267458)

Finds who takes a throw at second. The target keeps the address of the second baseman's position in a
register it saves, worked out after the first call of `GetBasePosition`. The compiled code works it out later.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Players through `GetPlayer`, both distances from `mPosition` | 97.491806% objdiff; 80.3%, 122 instructions against 122. |
| Positions through `GetPosition()` | 81.1%, 122 instructions. |
| Players read from `mScene->mPlayers` | 69.1%, 121 instructions. |
| The base's position in a local | 38.7%, 116 instructions. |
| 32400.0f written out in both comparisons | 65.8%, 121 instructions. |

The first form is kept.
