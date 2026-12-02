# FILESYS_opstatus

GV4E69-rev0, `src/realcore/realfile/filesys.cpp`, 0x803F9664.
ProDG 3.9.3 with the existing realcore flags.

- Validating the token first and reading the status from its slot gives 53.57895% in objdiff. The compiler preserves the token in a register across OPVALID. The target stores it in the frame, reloads its low byte and places the invalid return after the valid branch.
- Naming the slot-table member as a standalone external instead gave 63.05263%, but used an r13-relative load for a member of the device state. The source retains the owning state declaration.
