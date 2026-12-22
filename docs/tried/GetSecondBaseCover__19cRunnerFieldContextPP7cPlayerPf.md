# cRunnerFieldContext::GetSecondBaseCover (0x80267458)

Finds who takes a throw at second. Exact (100% objdiff) with the shortstop fetched first and both positions
through `GetPosition()`.

The percentages are from trial.py, except the second row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The shortstop first, positions through `GetPosition()` | Identical, 122 instructions. |
| The second baseman first, both distances from `mPosition` | 97.491806% objdiff; 80.3%, 122 instructions against 122. |
| The second baseman first, positions through `GetPosition()` | 81.1%, 122 instructions. |
| Players read from `mScene->mPlayers` | 69.1%, 121 instructions. |
| The base's position in a local | 38.7%, 116 instructions. |
| 32400.0f written out in both comparisons | 65.8%, 121 instructions. |
| A helper for the distance of a player from a base | 62.6%, 121 instructions. |
| The two distances declared first and set after | 72.1%, 122 instructions. |

The first form is kept.
