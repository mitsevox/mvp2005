# CPU swing timing from two random draws (0x801D6538)

| Form | GV4E69-rev0 result |
| --- | --- |
| Compute the first draw through named lower endpoint and factor locals before the stores | 81.89% objdiff, 104 instructions versus 100 |
| Direct assignment of the interpolated factor and reuse of the enabled flag value | 88.48% objdiff, 100 instructions |

The second draw and the rest of the timing calculation align in the focused comparison. The
remaining differences are in the two initial flag stores and the schedule of the first draw's
input loads. The direct form is retained for comparison.

Exact (100% objdiff) with two separate word stores and the draws through `cTPScene::RandomFloat` inside `Interpolate`.
