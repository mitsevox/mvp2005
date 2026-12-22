# SceneSounds::GetLandingArea (0x80022F88)

All 198 instructions are there. In the third call of FindNextEventTime, at 0x8002309C, the target loads
the kind before the time (`li r4,11`, then `fmr f1,f31`), as it does in the second. Ours does the
opposite in the third call only.

| Form | Measured result |
| --- | --- |
| `groundTime` from `ball->FindNextEventTime(0.0f, 11)` (retained) | 99.0% in the report, 198 instructions for 198; the other rows give the share of equal lines |
| the three times in one declaration, declared first and assigned later, or the last one const | the same instructions as the retained form |
| `area` declared before the barrier is looked at | the same instructions as the retained form |
| `barrier` before the three times | 198 for 198, 95.5% |
| `barrier` filled member by member | 195 for 198, 81.4% |
| 0.0f in a local, const or not | 199 for 198, 95.7% and 93.7% |
| `groundTime > standsTime`, `groundTime > fenceTime` | 198 for 198, 98.5% and 99.0% |
| `scene->mBall` in the third call | the third call is right, but 198 for 198 at 93.4%: one more register is saved |

What orders the two loads is unknown.
