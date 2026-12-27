# Commentator::OnHomeRunFlight (0x8004DC60)

The home run is still in the air. The function asks for both scores and does nothing with them.

| Form | Measured result |
| --- | --- |
| both scores in locals that nothing reads (the best plausible form) | 99.33% objdiff, 24 instructions for 24, 75.0% |
| dead code after them that takes the absolute value of `play->mLead` | identical, but nothing shows that EA wrote it |
| `if (play->mHalf == 1) { homeRuns += play->mRunnersOn + 1; }` behind the scores | identical, and as little shown by the target |
| `if (play->mBattingSide == TEAM_HOME) { homeRuns += play->mRunnersOn + 1; }` (retained, a labelled fake match) | identical |
| the same with an `else` that adds to the other score | 27 for 24, 90.2% |
| the runs added without a test, or `play->mRunnersOn + 1` or `play->mLead` in a local that nothing reads | the same instructions as the plausible form |

The target saves and restores r29 as well, without using it: it held `play`, for something behind the two
scores that was optimized away. What that was is unknown.
