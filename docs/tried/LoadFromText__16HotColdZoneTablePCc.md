# HotColdZoneTable::LoadFromText

GV4E69-rev0, 0x80531374, pinned ProDG profile for `tourneylogic_all.cpp`.

The only difference is the first hand's letter. Retail keeps the `R` comparison in cr7 and reuses it
when it picks the row, and compares with `r` again. ProDG keeps the first comparison instead. Scores
are instruction likeness; retail has 233 instructions.

| Form | Result |
| --- | --- |
| The letter assigned inside the first test, then `if (r or R) 1 else 0` (committed) | 97.4%, 233 instructions |
| Every test reads `*cursor` again | 75%, 232 instructions |
| One `char` or `int` local read before the test | 75.7%, 232 instructions |
| The row picked by a `switch` on the letter | 98.3%, 233 instructions; the row test compares `R` first |
| The row test written with `R` before `r` | 98.3%, 233 instructions; same order fault |
| An inline helper for both r or R tests, returning `int` or `bool` | 72% to 74%, 242 to 248 instructions |
| Two locals, a `char` for `r` and an `int` copy for the other letters | Exact, but nobody writes that; not used |
