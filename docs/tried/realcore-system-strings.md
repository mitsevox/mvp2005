# RealSystem and RealStd holdouts

GV4E69-rev0, ProDG 3.9.3 with the existing RealCore profile. The functions below
remain comparison-only and retain their retail bodies in the linked executable.

- `CPU_detect` (0x804004D0). The SDK clock macro and `strcpy` give the
  correct fields and an inline 14-byte copy, but GCC materializes the clock
  address with an extra instruction and schedules different registers. The
  original processor record layout beyond the accessed fields is unresolved.
- `REAL_addexit` and `REAL_removeexit` (0x80400690 and 0x804006FC). A bounded
  duplicate check gives the registration routine's first scan. Simple indexed
  searches for the destination slot choose a counter loop or update-form load.
  The retail second scan and removal use an explicit index for each access.
  Bounded scans, early exits and an end-of-table break did not yield the
  complete instruction sequence.
- `TIMER_waitdeadline` (0x80400E18). The C loop tests the deadline, runs due
  tasks with null context and yields. ProDG puts zero loads separately on the
  callback and return paths. The retail loop shares a single load before its
  branch. Equivalent early-return and break forms did not reproduce it.
- `USTR_decodehex` (0x80402EF8). The source accepts the same lowercase digits,
  widens unescaped bytes and consumes six input bytes after recognizing an
  escape. The bounded digit loop and cursor updates still compile differently.
- The numeric-form helper at 0x8040333C remains assembly. Its callers and digit
  helpers are identified, but its format controls are still underdetermined.
