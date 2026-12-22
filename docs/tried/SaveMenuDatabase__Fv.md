# SaveMenuDatabase

GV4E69-rev0, `src/gc/exception/main.cpp`, 0x8014C3DC. ProDG 3.9.3 with the unit's flags. 99.43% (objdiff), 35 of 35 instructions.

Only the order of two loads before the call to `TransferSections` differs: the target loads the
buffer into r4 (0x8014C438) before the database manager into r3 (0x8014C440), ours the other way
round. `RestoreMenuDatabase` has the same difference.

- Inline wrappers around the call, with the arguments in several orders: no change.
- Getters for the manager and the buffer, returning a pointer or a reference: no change.
- Locals for the buffer, the size, the manager or the sections; reference parameters; casts: no change.
- The writer declared first in the function: 73.2%, 36 instructions.
- An inline that takes the values and makes the writer itself: 65.8%, 38 instructions.
