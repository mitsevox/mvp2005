# parsechunks

GV4E69-rev0, `src/realcore/realfile/stream.cpp`, 0x803FD010. Exact since 2026-12-31 through one labelled fake match, a local for a zero. EA's own form is still open. The percentages are from trial.py.

The original loads the zero that ends the greedy mode into r24 before it takes the lock. A plain `stream->greedy = 0` gets its zero next to the store.

| Form | Instructions | Alike |
| --- | --- | --- |
| `stream->greedy = 0` | 184 | 86.7% |
| The same through a `const int` local set before the lock | 184 | 86.7% |
| Cancellation flag set in both branches, or tested directly | 184 | 82.2% to 86.7% |
| `int greedy = 0;` before the lock, stored after the test (used, `// FAKEMATCH:`) | 185 | exact |

The variable never holds anything but the zero. It does show that something in EA's source gives the value a life of its own across the lock.
