# DrawLaunchAngleAdjustment

For a large adjustment, the target interpolates within a positive or negative
angle range. In the middle band, it draws the sign branch and then the value.

| Form | GV4E69-rev0 result |
| --- | --- |
| Four constant endpoints, separate magnitude branches and the recorded Random calls | 91.91216% objdiff. The instruction trial reports 147 of 148 target instructions with 52.9% sequence likeness. |
| The same endpoints with nested `Interpolate` calls, `abs(float)` and the draws through `cTPScene::RandomFloat` | 99.96% objdiff, 148 of 148 instructions. The negative direct branch keeps its interpolation temporary at sp+24 where the target has sp+32. |
| The positive test reversed, so the negative arm comes first | 88.2% by trial.py. |
| A conditional expression for the two arms | 87.2% by trial.py. |
| `fabsf` in place of the overloaded `abs` | 85.7% by trial.py. |
| One result variable for all the draws | 41% to 51% by trial.py. |
| Returns in place of the `else` arms | 95.9% by trial.py. |
