# cPlayer::GetRunTime between two points (0x80248370)

**89.3% (trial comparison; report 99.46%), 2026-12-22, player lane.** Same 56 instructions. The
player and `option` have each other's saved registers; nothing else differs. About 20 forms were
tried, and none swapped them.

| Source form | Normalized trial similarity |
| --- | ---: |
| the far case tested first (committed) | 89.3% |
| the near case tested first | 76.1% |
