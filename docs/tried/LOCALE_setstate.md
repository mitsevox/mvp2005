# LOCALE_setstate

GV4E69-rev0, `src/realcore/realstd/locale.cpp`, 0x80402BEC.
ProDG 3.9.3 with the existing realcore flags.

- Writing the two little-endian bytes directly produces 84.0% in objdiff. The
  first halfword store at 0x80402BF4 is still absent.
- Writing the native halfword and reversing its bytes in place with a saved
  high byte gave 9 words against 7 and 50.0% in the instruction comparison.
  Moving the low byte through the temporary instead also emitted 9 words.
- Writing the native halfword and then using a separate inline routine that
  reads the halfword and serializes it gave 8 words and 53.3%. ProDG adds a
  register copy and changes the store order.
- A native store followed by writes from the unchanged value can reproduce
  all 7 words. Those byte writes replace the whole native store, and the
  reason for that sequence in the original is unresolved. The direct
  serialization remains in the measured source.
