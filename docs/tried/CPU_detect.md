# CPU_detect

GV4E69-rev0, `src/realcore/realsystem/cpudetect.cpp`, 0x804004D0.
ProDG 3.9.3, existing RealCore profile. Objdiff measures 51.4%.

- The SDK clock macro and `strcpy` give the observed stores and an inline
  14-byte copy. GCC materializes the clock address with an extra instruction
  and schedules different registers. The purpose of the zero word and the
  final two bytes of the storage remain unresolved.
- The function returns the clock: the target loads it into r3 and copies it to
  r10 for the store, and the game loop uses the result (0x80148594). The return
  value costs our compile a saved register, so objdiff
  measures 51.4%; the same body declared void measures 61.4%.
