# Replay state reset

`GV4E69-rev0`, 0x801A7394, the existing `ai_all` SN GCC 2.95 profile.

The earlier form cleared replay state using individually named members and copied the zero
position. It measured **99.73913%** with objdiff. The target and compiled functions both used
23 instructions. ProDG scheduled the three stores at +0x24, +0x30 and +0x34 differently.

| Source form | Trial similarity |
| --- | ---: |
| Separate assignments to each state member | 91.3% |
| Reverse the adjacent clock and state assignments | 91.3% |
| Move the float clock assignment to the end | 91.3% |
| Chain the assignments that write zero | 69.6% |
| Clear the members in declaration order | 39.1% |
| Clear the pending flag and deadline together after the position | 87.0% |
| Clear the pending flag and deadline together after the other resets | 91.3% |
| Clear the pending flag before the clock and the deadline immediately after it | 87.0% |
| End with the deadline followed by the float clock | 91.3% |
| Clear the deadline, then the pending flag, after the other resets | 100.0%, retained |
| Clear the deadline, then the pending flag, immediately after the position | 87.0% |

Trial percentages compare normalized instructions with `tools/match/trial.py`.
