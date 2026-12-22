# cDefSubstitutionMgr::WarmUpReliever (0x801AC258)

Decides who joins the bullpen and who has to leave it. The committed code has 141 instructions
against 207. The difference is one block at the end that the target keeps although no path
reaches it, and with it the larger stack frame and other saved registers.

The block starts after the reliever has begun to throw, when `mFlag44_1` of the pitcher on the
mound is clear and `mPitchEventCount` is above 1. The target then sets a
register to 0, compares it with 0 and branches away (0x801AC4A0). Behind that stands a trip to
the mound for `kReplaceTired`: a roll under 0.4 (Random with line 673), or more than five innings
left and at most one out, with the pitcher's side in the field.

| Form | GV4E69-rev0 result |
| --- | --- |
| Without the block (committed) | 64.82% objdiff, 43.7% in the trial compare, 141 instructions. |
| A flag that is never set in front of the block | 66.38% objdiff, 43.6% in the trial compare, 146 instructions. GCC drops the block, and the flag is our invention. |
| `if (false && ...)` in front of the block | 41.9% in the trial compare, 146 instructions. |
| Four flags, each set only when the one before it is | 100%, but nobody would write it. Not used. |

The second `reliever == leaving` test can never be true after the first. It is in the code because
the target has both (0x801AC348 and 0x801AC35C).

Open: what EA tested in front of the block, so that GCC kept it.
