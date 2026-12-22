# FnRunBlender::FindMatchTime

GV4E69-rev0, 0x803D0944, 0x2C8 bytes. It looks for the frame where the run reaches a point of the stride. 178 instructions of 178, 96.6% alike. The target loads the constant of the int to float conversion before the test of mMaxTime (0x803D09AC, 0x803D09B8) and stores the phase's zero after it. Ours loads the constant after the test.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The step written out as 1, or a const int step | 161 instructions, 41.9% | The target multiplies by the step, so it is a variable. |
| current in place of the second read of phase.mValue | 177 instructions, 89.6% | The target loads the value again for the difference. |
| phase declared before, between and after the other variables | 96.6% | The code doesn't change. |
| mMaxTime in a local, the test nested, the operands swapped, the conversion written out | 96.6% or lower | The constant stays after the test. |
