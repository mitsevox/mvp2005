# Weighted substitution selection

`GV4E69-rev0`, 0x801B58D4, ai_all's existing SN GCC 2.95 profile.

The retained source makes one cumulative pass over the squared scores after drawing a random
fraction of their sum. Objdiff measures 62.35%. The source keeps the retail arithmetic order
and stops unless the draw exceeds the running weight, including the unordered comparison case.
Retail calculates the first cumulative entry outside the remaining search loop and spills the
total to two stack slots before the draw. These are the outstanding code generation differences.

| Source expression | Trial similarity |
| --- | ---: |
| Indexed `for`, returning the first qualifying player | 54.0% |
| `while`, assigning the player and breaking | 59.67% |
| Condition accumulates the next weight, with an explicit bound inside the loop | 56.35% |
| Outer bounds check with `do while` search | 54.02% |
| Guarded initial sum followed by a `while (draw > running)` search | 58.24% |
| Copying the total before calling Random, across those alternate loop shapes | 52.27–56.83% |

The local trials used `tools/match/trial.py`'s normalized instructions and similarity calculation.
