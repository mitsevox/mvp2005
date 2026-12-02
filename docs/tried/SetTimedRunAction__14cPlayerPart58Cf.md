# SetTimedRunAction__14cPlayerPart58Cf at 0x80254FD8

The caller at 0x8027C284 passes a delay in f1. The body sets runner part +0x48 to the current scene time plus that delay. The new body loads the saved delay before saving the raw frame word. The retail instruction sequence loads the frame multiplier, saves the raw word, then reloads the delay.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Add the parameter to the inline frame-to-seconds expression | 98.75% |
| Put the frame-to-seconds expression first in the sum | 98.75% |

`player_all.cpp` remains `NonMatching` and links the original code.
