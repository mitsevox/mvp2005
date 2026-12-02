# getstringidbyindex

GV4E69-rev0, `src/realcore/realstd/locale.cpp`, 0x80402C24.
ProDG 3.9.3 with the existing realcore flags.

- A typed four-byte index entry and a shared little-endian halfword reader
  score 86.70588% in objdiff (32 compiled words against 34). The call and its
  comparison key match. The compiler keeps the result in r9, folds the
  entry's +2 offset into the byte loads and uses a shared return value
  register. The target tests r3 before adding +2 and branches separately for
  a missing entry.
