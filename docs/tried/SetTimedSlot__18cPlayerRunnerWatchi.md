# SetTimedSlot__18cPlayerRunnerWatchi at 0x80250180

The caller at 0x801E8B64 supplies a slot. Retail stores 0 and the slot to +0x88 and +0x84 and sets +0x80 to the current scene time plus 0.2 seconds. The retained source schedules the stores and constant loads differently.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Clear the empty flag, set the slot and add the duration to the inline frame conversion | 48.92% |
| Save the unsigned frame in a local before setting the slot and use scene time first in the addition | 38.54% |

`player_all.cpp` remains `NonMatching` and links the original code.
