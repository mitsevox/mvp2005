# SHAPE_name

Target `GV4E69-rev0`, address `0x803EC814`, unit `shpsubs.cpp`.

The current C uses the directory entry array and retains the four-byte copy, zero result for
an index at or above the count, and caller buffer return. Objdiff reports 87.5% with the
existing RealGraph ProDG profile.

`trial.py` reports 7 of 10 instructions identical. The original scales the index into
`r9`, adds the directory base and loads the word at displacement 16. The declaration with an
inline directory array scales the index into `r0`, adds 16 to the base and uses an indexed load.
Both address the same storage. The file stays `NonMatching`.
