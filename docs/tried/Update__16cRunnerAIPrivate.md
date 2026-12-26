# cRunnerAIPrivate::Update (0x802649B4)

The runners' part of a frame. The switch and the part after a pitch both compare the phase with ENDPITCH.
The compiled code keeps the first comparison's condition register across the block with `mfcr` and `mtcrf`,
and the target compares again.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| One inline per case, the phase handed to two of them, and empty cases for NONE and COUNT. | 98.735330% objdiff; 64.3%, 938 instructions of 937. |
| The phase in a local before the switch | 64.3%, 938 instructions of 937. |
| `mPhase` read again in UpdateReturn | 64.3%, 938 instructions of 937. |
| `phase != RUNPHASE_ENDPLAY` in UpdateReturn | 64.3%, 938 instructions of 937. |
| The phase in UpdateReturn from a const local, a member function or a switch, about 350 forms | 938 instructions of 937, with `mfcr` and `mtcrf` in each. |
| No case for COUNT | 64.5%, 934 instructions of 937. |
| No case for NONE or COUNT | 64.1%, 932 instructions of 937. |

The first form is kept. The two empty cases give the target's order of comparisons.
