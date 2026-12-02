# USTR_decodehex

GV4E69-rev0, `src/realcore/realstd/Unk80402EF8.cpp`, 0x80402EF8.
ProDG 3.9.3, existing RealCore profile. Objdiff measures 44.150944%.

- The source accepts lowercase digits, widens unescaped bytes and consumes
  six input bytes after recognizing an escape. The bounded digit loop and
  cursor updates compile differently from the retail sequence.
- The separate numeric formatting helper at 0x8040333C remains unreconstructed.
  Its callers and digit helpers are identified, and its format controls remain
  underdetermined.
