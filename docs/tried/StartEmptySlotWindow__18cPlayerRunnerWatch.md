# StartEmptySlotWindow__18cPlayerRunnerWatch at 0x802501E0

The caller at 0x801E8B54 opens a half-second window with the slot set to -1. The retained source schedules the flag and slot stores before the frame conversion. Retail schedules them later and uses the loaded duration directly without reloading its stack home.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Set the no-slot sentinel and the empty flag, then add the duration to the inline frame conversion | 44.56% |
| Save the unsigned frame before setting the flags and use scene time first in the addition | 35.16% |

`player_all.cpp` remains `NonMatching` and links the original code.
