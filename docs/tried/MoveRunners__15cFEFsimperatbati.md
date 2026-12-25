# cFEFsimperatbat::MoveRunners (0x804953EC)

GV4E69-rev0, `src/common/frontend/screens/fefsimperatbat.cpp`. ProDG 3.9.3,
`-Os -G0 -ffloat-store -ffast-math`.

- Moves the runners of the last at bat to their new bases and remembers who is on base. 434
  instructions against 434, one of them different (99.86% in the report): in the last loop, the roster
  index that has just been read for `mRunners[base]` goes to the register of the test with
  `clrlwi r0,r9,24` in the target, and with `mr r0,r9` in ours.
- Counted by position, 433 of the 434 are the same. No change with: the index in an int local, a
  pointer to the runner on the base, a cast of the tested value to `unsigned char`, `& 0xFF` on the
  value that is stored, a subtraction in place of the comparison.
- Worse: `<` in place of `!=` 431; a local for both the store and the test 368; the assignment inside
  the test 367 (439 instructions); the test of the runner on the base in place of the copy 364 (441);
  an `unsigned int` member 361 (435). Get and set functions for the member gave 363 to 429 or no
  change. About 75 wordings in all.
