# Commentator::OnHomeRunFlight (0x8004DC60)

The home run is still in the air. The function asks for both scores and does nothing with them.

| Form | Measured result |
| --- | --- |
| both scores in locals that nothing reads (retained) | 99.33% objdiff, 24 instructions for 24, 75.0% |
| dead code after them that takes the absolute value of `play->mLead` | identical, but nothing shows that EA wrote it |
| `if (play->mHalf == 1) { homeRuns += play->mRunnersOn + 1; }` behind the scores | identical, and as little shown by the target |

The target saves and restores r29 as well, without using it: it held `play`, for something behind the two
scores that was optimized away. What that was is unknown, so the form that matches is not used.
