# cBatterAICPU::SetSwingTimingWithSmallRandomAdjustment (0x801D5650)

The CPU first establishes the swing timing and then applies the existing timing
spread with a random factor in the -0.5 to 0.5 range. The draw carries the
batteraicpu.cpp path and line 2084.

| Form | GV4E69-rev0 result |
| --- | --- |
| Use the batter interpolation helper in the final timing assignment | 99.32204% objdiff, 59 instructions as in the target. |
| Save the scene or generator first | 88.1356% alike in the instruction trial for either, the same as the direct form in that trial. |
| Draw into a separate local before interpolation | 50.0% alike in the instruction trial, 61 instructions against 59. |
| Use named endpoints and compute the interpolation separately | 50.0% alike in the instruction trial, 65 instructions. |

The close form still assigns the two constants and the scene pointer to
different volatile registers in the draw setup.

Exact (100% objdiff) with the draw through `cTPScene::RandomFloat` inside `Interpolate`.
