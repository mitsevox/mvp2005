# ClearDatabaseLabelRow

GV4E69-rev0, 0x805A05A4, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Clear the full label prefix, then clear the stored word and both metadata bytes. ProDG shares a zero register and schedules the independent stores differently, leaving one fewer instruction. | 81.35294% |

The typed source remains for comparison. The linked build retains the retail body.
