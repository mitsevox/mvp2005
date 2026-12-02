# reservehandle

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803FAA84.
ProDG 3.9.3 with the existing realcore flags.

- A locked table scan with a typed handle cursor gives 53.57895% in objdiff. The compiler rotates the scan and recomputes the index after unlock. The target keeps the scaled index and device base across the unlock.
- Declaring the handle table independently measured 53.44737% and emitted SDA addressing in place of the device member at the return.
