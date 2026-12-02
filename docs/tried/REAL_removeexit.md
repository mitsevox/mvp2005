# REAL_removeexit

GV4E69-rev0, `src/realcore/realsystem/exit.cpp`, 0x804006FC.
ProDG 3.9.3, existing RealCore profile. Objdiff measures 58.0%.

- The source searches for the callback and clears the first matching slot.
  The retained loop uses an update-form load; retail indexes each access.
- Bounded scans and moving the store or end-of-table check into the loop
  failed to reproduce the separate first-slot clear and following loop.
