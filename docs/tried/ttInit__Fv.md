# ttInit

GV4E69-rev0, `src/realcore/realsystem/timerthread.cpp`, 0x8040015C,
ProDG 3.9.3 with the existing RealSystem profile.

- Addressing the SDK control record at the existing combined data label and
  taking the end of its 4096-byte stack gives 92.411766% in objdiff
  (33 instructions against 34, 89.6% alike in trial.py). The target materializes
  the stack-end address independently. The compiled version adds the full
  control-record and stack size to the address of the SDK record. Both
  expressions denote the same top of stack.
