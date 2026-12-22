# cPlayer::GetRunTime between two points (0x80248370)

**89.3% (trial comparison; report 99.46%), 2026-12-22, player lane.** Same 56 instructions. The
player and `option` have each other's saved registers; nothing else differs. About 35 forms were
tried, and none swapped them. Both are used three times, and `option` lives one instruction less
(27 against 28), so the compiler gives it the first register.

| Source form | Normalized trial similarity |
| --- | ---: |
| the far case tested first (committed) | 89.3% |
| the near case tested first | 76.1% |
| the call as a member of the start target | 87.5% |
| `option` as a bool, a char or unsigned | 89.3%, same code |
