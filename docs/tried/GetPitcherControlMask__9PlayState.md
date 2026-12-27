# PlayState::GetPitcherControlMask (0x8001F030)

The target adds up five counts over the last three innings of the pitcher's side, then compares the
strikes with the pitches and the walks and hits with the batters.

| Form | Measured result |
| --- | --- |
| five `[side][i]` arrays added up in one loop (the best plausible form) | 94.65% objdiff, 121 instructions for 122 |
| one of the arrays through a pointer to the side's row | 122 for 122, 48.4% instruction similarity |
| the arrays as flat ones indexed with `side * 3 + i` | 119 for 122, 49.0% |
| `int team = side;` behind the loop, used for `mIsStarter` and the last `mUnk2F8` (retained, a labelled fake match) | identical |
| the same, used for the last `mUnk2F8` alone | identical |
| the same, used for `mIsStarter` alone | 121 for 122, 58.4% |
| the pitches added up as ints without a cast | the same instructions as the plausible form |

The target works out `side * 4` twice, where the plausible form keeps it in a register, and its stack
frame is 8 bytes larger. So the side is in a second variable behind the loop. Where
it came from is unknown. 1,504 forms with inline functions for the starter and the innings, and with the side asked for
again, gave none that is identical, and neither did 5,580 random rewrites of the plausible form.
