# cBatterAI::GetAimedHitAngle (0x801C6FD8)

The target reads mSwing.mUpDown. It returns 11.0 when the magnitude fails the at-least-0.28
test. Outside that range it uses -3 times the magnitude for the negative side and 31
times the value for the positive side.

| Form | GV4E69-rev0 result |
| --- | --- |
| Local component and early returns | 47.421 percent objdiff. |
| Reusable magnitude helper and one result local | 34 instructions against 38 and 22.2 percent likeness in trial.py. |

The retail stores at sp+8/+12/+16/+20/+24 do not establish the original local representation.
The source keeps the measured scalar behavior.

Exact (100% objdiff) with one result, the constant scales and a mutable copy of the upper scale.
