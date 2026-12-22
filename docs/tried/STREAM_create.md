# STREAM_create

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD964. ProDG 3.9.3 with the existing RealCore flags. 150 instructions against 152, 70.2% of them alike (97.9% in objdiff).

What is left: five comparisons pick the largest read by the space for data. The original computes `size - overhead` again at 0x40000, the last of them, although the difference is already in a register. The retained source compares the same variable five times. The rest of the difference is the register order that follows from it.

| Form of the last comparison | Instructions | Alike |
| --- | --- | --- |
| `bufferSize < 0x40000` (retained) | 150 | 70.2% |
| `size < overhead + 0x40000` | 150 | 90.1% |
| `-overhead + size`, `size + -1 * overhead` or `size - (overhead + 1) + 1`, there or in the initializer | 152 | exact |

About 600 other forms were tried: the difference written out in some or all of the comparisons, unsigned types, pointer differences from the end of the buffer, nested assignments and conditional expressions. None gives the second subtraction. The three exact spellings only hide the common expression from the compiler, so they are not used.
