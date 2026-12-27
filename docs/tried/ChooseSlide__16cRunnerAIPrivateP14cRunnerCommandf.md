# cRunnerAIPrivate::ChooseSlide (0x802601E0)

Picks how a runner comes into the base. Exact since 2026-12-27 through one labelled fake match, an empty loop
between two reads. EA's own form is still open. The target loads `mInt30` (0x80260298) and then `mTargetBase`
(0x8026029C) of the movement part, and the plain forms do it the other way round.

The percentages are from trial.py with the names of the data left out, except the first row's objdiff
figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The base held in `last`, then the base bound for in `move`, compared as `last != move`. | 99.950000% objdiff; 99.6%, 240 instructions of 240. |
| The two loads in the other order | 99.6%, 240 instructions. |
| Both through `GetTargetBase()` and `GetInt30()` of the runner | 99.6%, 240 instructions. |
| Both through the getters of the movement part | 99.6%, 240 instructions. |
| The loads written inside the comparison | 99.6%, 240 instructions. |
| The comparison kept in a bool | 99.6%, 240 instructions. |
| `move != last` | 99.2%, 240 instructions. |
| `IsStaying()` | 99.2%, 240 instructions. |
| Both read from the runner, without the reference | 84.3%, 239 instructions of 240. |
| `move` set inside the block | 84.8%, 241 instructions of 240. |
| Either one through a `const int&` | 84.3%, 239 instructions. |
| An empty `do { } while (0);` between the two loads, `mInt30` first (used, `// FAKEMATCH:`) | Identical, 240 instructions. |

A debug macro that is compiled out leaves such a loop, but nothing in the binary shows a debug check in this
place.
