# Commentator::OnHomeRunFlight (0x8004DC60)

The home run is still in the air. The function asks for both scores and does nothing with them.

| Form | Measured result |
| --- | --- |
| both scores in locals that nothing reads (retained) | 99.33% objdiff, 24 instructions for 24, 75.0% |
| dead code after them that takes the absolute value of `play->mLead` | identical, but nothing shows that EA wrote it |

The target saves and restores r29 as well, without using it: a value that lived there was optimized away.
Which one is unknown, so the form that matches is not used.
