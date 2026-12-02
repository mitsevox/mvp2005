# FREE_findlargest

GV4E69-rev0, `src/realcore/realmem/memlist.cpp`, 0x803EDCEC.
ProDG 3.9.3 with the existing RealMem flags.

- Checking the sentinel before filtering by usable size gives 54.125% in objdiff. Retail filters candidate sizes before checking the sentinel.
- The current scan skips undersized entries, then tests the next candidate's tag. It gives 60% and 31 instructions against 40. The compiler reuses the adjusted size from the test, while retail reloads the size from the chosen block. Retail also emits a separate first-candidate check in the forward arm.
