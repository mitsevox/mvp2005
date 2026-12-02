# Replay state reset

`GV4E69-rev0`, 0x801A7394, the existing `ai_all` SN GCC 2.95 profile.

The retained form clears replay state using individually named members and copies the zero
position. It measures **99.73913%** with objdiff. The target and compiled functions both use
23 instructions. ProDG schedules the three stores at +0x24, +0x30 and +0x34 differently.

| Source form | Trial similarity |
| --- | ---: |
| Separate assignments to each state member | 91.3% |
| Reverse the adjacent clock and state assignments | 91.3% |
| Move the float clock assignment to the end | 91.3% |
| Chain the assignments that write zero | 69.6% |
| Clear the members in declaration order | 39.1% |

Trial percentages compare normalized instructions with `tools/match/trial.py`.
