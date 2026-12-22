# ChooseFreeAgent (0x80561FA8)

Finds a club the free agent to go for. Every instruction is there; the count of the list, read for the
start of the loop, is in r9 in the target and in r0 in the compiled form.
The percentages are from trial.py, except the first row's objdiff figure.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `for (int i = affordable.GetCount() - 1; i >= 0; --i)` | 99.94% objdiff; 98.8%, 161 instructions of 161. |
| The count in a variable; `i` declared before the other variables; an unsigned `i`; `--i >= 0` in the test; a `while` | 98.8%, 161 instructions, the same difference. |
| The variables declared before the list | 94.4%, 161 instructions. |

The first form is kept.
