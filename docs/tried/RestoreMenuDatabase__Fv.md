# RestoreMenuDatabase

GV4E69-rev0, `src/gc/exception/main.cpp`, 0x8014C468. ProDG 3.9.3 with the unit's flags. 99.38% (objdiff), 32 of 32 instructions.

Only the order of two loads before the call to `TransferSections` differs: the target loads the
buffer into r4 (0x8014C490) before the database manager into r3 (0x8014C498), ours the other way
round. `SaveMenuDatabase` has the same difference, and its file lists the forms tried for both.
