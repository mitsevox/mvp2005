# REAL_addexit

GV4E69-rev0, `src/realcore/realsystem/exit.cpp`, 0x80400690.
ProDG 3.9.3, existing RealCore profile. Objdiff measures 46.48148%.

- A bounded duplicate check gives the first scan. The retained first-free
  search chooses a counter loop. The retail search indexes each access and
  stores to slot zero directly when empty.
- A bounded search followed by a store, a loop with an early exit and a loop
  with an end-of-table break still differ in loads, branches or register use.
