# FindDatabaseIndexedRowSequenceWord

GV4E69-rev0, 0x8053CC28, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Return early when the player is not in the row, then search the rotation (`mRotation`). ProDG places the common miss path before the scan and shares a different exit. Both emit 29 instructions. | 83.793106% |

The flat row layout emits 26 of 29 instructions and compares at 61.82% instruction-only. Using the list member keeps the original base address calculation.

The typed source remains for comparison. The linked build retains the retail body.
