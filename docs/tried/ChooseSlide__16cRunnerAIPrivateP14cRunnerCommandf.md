# cRunnerAIPrivate::ChooseSlide (0x802601E0)

Picks how a runner comes into the base. One pair of instructions differs: the target loads the base held
(+0x30 of the movement part) and then the base bound for (+0x38), and the compiled code the other way round.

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
| An empty `do { } while (0);` between the two loads, as a debug macro that is compiled out leaves | Identical, 240 instructions. |

The first form is kept. The last one is not used: nothing in the binary shows a debug check in this
place, and the loop alone is only there for the order of the two loads.
