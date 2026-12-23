# FindTradeOffer (0x80545BB8)

Lets the computer's teams look for moves. The committed form has one instruction more than the target. Our
compiler keeps the address of `signing` in a saved register for its two uses, the constructor and the call of
FindMove, and the target works it out twice. That moves the other saved registers by one, and nothing else
differs. The percentages are from trial.py, except the first row's objdiff figure. The target has 424
instructions.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The committed form | 99.1% objdiff; 81.7%, 425 instructions. |
| The date of the deadline made in the call | 80.0%, 423 instructions. |
| `i` declared in the loop, or at the top | 80.3% and 79.6%, 425 instructions. |
| `ticks` stored before SYNCTASK_run | 83.0%, 424 instructions. The two differ in order from the target. |
| `random` without its first value | 81.3%, 422 instructions. |
| A second variable for the second random number | 79.6%, 425 instructions. |
| `chance` without its first value | 81.3%, 422 instructions. |
| The local for the manager at the two options | 81.5%, 423 instructions. |
| One `message` for both branches | 81.5%, 425 instructions. |
| `signing` declared before `trade` | 81.0%, 425 instructions. |
| `signing` declared in the loop | 63.4%, 425 instructions. |
| A pointer to `signing` | 81.7%, 425 instructions. |
| The three tests before a trade nested | 81.7%, 425 instructions. |
| A local for the other team of the trade | 80.5%, 416 instructions. |
| `continue` for the user's clubs | 81.7%, 425 instructions. |
| Two ifs in place of CLAMP | 87.0%, 424 instructions. The code of the limits is another. |
| MAX and MIN in place of CLAMP | 76.7%, 423 instructions. |
| `chance` worked out in one expression | 74.2%, 422 instructions. |
| `most * part * part * part` | 80.6%, 425 instructions. |
| `moves` by a conditional expression | 81.0%, 425 instructions. |

A third use of the address in another block would give the target's code. None is known, so the first form is
kept.
