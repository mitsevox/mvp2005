# LOCALE_getstr

GV4E69-rev0, `src/realcore/realstd/locale.cpp`, 0x80402CAC.
ProDG 3.9.3 with the existing realcore flags.

- Resolving the optional index, then selecting a language block and checking
  the string count, scores 94.23077% in objdiff (77 compiled words against
  78). The compiler keeps the current string ID in r3, including the result
  of the index helper, where the target moves it through r7. The last
  relative offset then uses different registers for the base and bytes.
