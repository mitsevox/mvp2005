# cBatterAICPU::AimBuntForHit (0x801D34E4)

The routine draws a value between 0.7 and 1 for the first CPU swing field and writes
zero to the second. The random call at 0x801D3530 carries batteraicpu.cpp line 1362.

| Form | GV4E69-rev0 result |
| --- | --- |
| Explicit locals and multiplication by a unit scale and the reciprocal of the integer draw range | 89.920 percent objdiff. |
| Interpolate the sample and assign directly to the first field, then clear the second | 99.600 percent objdiff, 50 instructions. |
| Clear the second field before obtaining and storing the first value | 50 instructions and 70.0 percent likeness in trial.py. |

The middle form has the target instruction order with a different volatile register for
the scene pointer and the low endpoint's constant address.

Exact (100% objdiff) with the draw through `cTPScene::RandomFloat` inside `Interpolate`.
