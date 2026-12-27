# cRunnerAIPrivate::GetGroundBallCaution (0x802609E8)

How much more time a runner wants before running on a ground ball. Exact since 2026-12-27 through one labelled
fake match, a line that leaves `decided` as it is. EA's own form is still open. With the plain forms every
instruction is there in order, but the runner and `decided` are in each other's registers, r24 and r25.

The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `decided` declared after `in`, and `runner->mSlot` read for both tests. | 99.891304% objdiff; 97.8%, 230 instructions of 230. |
| The slot in a local before the tests | 97.8%, 230 instructions. |
| `decided` declared before `in` | 97.4%, 230 instructions. |
| `decided` declared at the top of the function | 96.5%, 230 instructions. |
| `decided` declared before `ball` | 94.3%, 230 instructions. |
| The slot in a local at the top of the block | 93.5%, 230 instructions. |
| A switch on the slot | 78.5%, 231 instructions of 230. |
| `GetSlot()` for either test or both | 97.8%, 230 instructions. |
| `decided` set in each branch on the slot | 96.5%, 230 instructions. |
| `decided` declared at the top and returned early | 96.5%, 230 instructions. |
| The lead from an inline, through the backend, or with the runs or the teams in locals, eleven forms | 97.8%, 230 instructions; both teams first 84.3%. |
| `ball` or the direction of the hit from an inline | 97.8% and 93.5%, 230 instructions. |
| The two first tests as two ifs, and the alignment in a local | 97.8%, 230 instructions. |
| The alignment as `>= 9 && <= 14` in place | 74.4%, 224 instructions of 230. |
| `return true` in the block | 70.1%, 232 instructions of 230. |
| `decided |= true` | 96.3%, 235 instructions of 230. |
| `decided` as an int that counts up | 96.8%, 233 instructions of 230. |
| `decided` cleared once more in the block for slot 12, or set only when it is not set yet | 97.8%, 230 instructions; 95.2%, 232. |
| `decided \|= false;` at the end of the block for slot 12 (used, `// FAKEMATCH:`) | Identical, 230 instructions. |

The last form points to one more use of `decided` in that block of EA's code.
