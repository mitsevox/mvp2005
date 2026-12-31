# STREAM_create

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD964, 152 instructions. Exact since 2026-12-31 through one labelled fake match, `-overhead + size` in the last of five comparisons. EA's own form is still open. The percentages are from trial.py.

Five comparisons pick the largest read by the space for data. The original computes `size - overhead` again at 0x40000, the last of them, although the difference is already in a register. The rest of the difference in the plain forms is the register order that follows from it.

| Form of the last comparison | Instructions | Alike |
| --- | --- | --- |
| `bufferSize < 0x40000`, as in the other four | 150 | 70.2% |
| `size - overhead < 0x40000` | 150 | 70.2% |
| `size < overhead + 0x40000` | 150 | 90.1% |
| `-overhead + size` (used, `// FAKEMATCH:`), `size + -1 * overhead` or `size - (overhead + 1) + 1`, there or in the initializer | 152 | exact |

About 600 other forms were tried: the difference written out in some or all of the comparisons, unsigned types, pointer differences from the end of the buffer, nested assignments and conditional expressions. None gives the second subtraction. The exact spellings only hide the common expression from the compiler.
