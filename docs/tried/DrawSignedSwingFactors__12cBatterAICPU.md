# cBatterAICPU::DrawSignedSwingFactors (0x801D28E4)

Three separate calls use batteraicpu.cpp lines 1132, 1135 and 1137. The
first draws the second swing factor in the 0.75 to 1 range, then the second
draw initializes the first factor. A final draw below 0.33 negates the first.

| Form | GV4E69-rev0 result |
| --- | --- |
| Direct draws into the two fields, then conditional sign change | 90.45977% objdiff and 87 instructions in the target and focused trial. |
| Name the unit scale once and reuse it for the second and third draws | 54.8571% alike in the instruction trial, 88 instructions. |
| Name the spread and its lower endpoint as well | 49.1620% alike in the instruction trial, 92 instructions. |

The target keeps the unit scale and the random conversion factor in different
saved registers and spills the unit scale before the next draw's setup.

Exact (100% objdiff) with the three draws through `cTPScene::RandomFloat`.
