# TIMER_waitdeadline

GV4E69-rev0, `src/realcore/realsystem/Unk80400DE4.cpp`, 0x80400E18.
ProDG 3.9.3, existing RealCore profile. Objdiff measures 79.666664%.

- The source tests the deadline, runs due tasks with null context and yields.
  GCC loads zero separately on the callback and return paths. Retail shares
  one load before the branch. Early-return and break forms still differ.
- The caller discards the result register. The comparison source returns zero
  to model its observed value, and the original return type is unresolved.
