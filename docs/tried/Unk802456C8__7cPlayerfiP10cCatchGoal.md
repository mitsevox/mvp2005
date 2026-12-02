# Unk802456C8__7cPlayerfiP10cCatchGoal at 0x802456C8

The watch at 0x802500A4 clears the player's pending selection. The active path stores a catch-goal pointer and the scene time plus the incoming delay. Current ProDG output schedules the reload of the delay and the scale constant differently from retail.

| Source form | Whole-unit objdiff |
| --- | ---: |
| Compute the frame-relative sum with scene time first | 99.04% |
| Compute the same sum with the incoming delay first | 99.04% |

`player_all.cpp` remains `NonMatching` and links the original code.
