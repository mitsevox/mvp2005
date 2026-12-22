# parsechunks

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD010. ProDG 3.9.3 with the existing RealCore flags. 184 instructions against 185, 86.7% of them alike (99.2% in objdiff).

What is left: the original loads the zero that ends the greedy mode into r24 before it takes the lock. The retained source stores `stream->greedy = 0` and gets its zero next to the store.

| Form | Instructions | Alike |
| --- | --- | --- |
| `stream->greedy = 0` (retained) | 184 | 86.7% |
| Cancellation flag set in both branches, or tested directly | 184 | 82.2% to 86.7% |
| `int greedy = 0;` before the lock, stored after the test | 185 | exact |

The last one is not used: the variable never holds anything but the zero, so it is a temporary with no meaning. It does show that something in EA's source gives the value a life of its own across the lock.
