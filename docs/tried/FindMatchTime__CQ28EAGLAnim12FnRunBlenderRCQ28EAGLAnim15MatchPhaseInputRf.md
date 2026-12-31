# FnRunBlender::FindMatchTime (0x803D0944)

Looks for the frame where the run reaches a point of the stride. Exact since 2026-12-31 through one labelled fake
match, a conversion of the step that nothing reads. EA's own form is still open. The target loads the constant of
the int to float conversion before the test of mMaxTime (0x803D09AC, 0x803D09B8) and stores the phase's zero after
it. The plain forms load the constant after the test.

The percentages are from trial.py.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The function without the extra line | 178 instructions of 178, 96.6%. |
| phase declared before, between and after the other variables | 178 instructions, 96.6%. |
| mMaxTime in a local, the test nested, the operands swapped, the conversion written out | 96.6% or lower. |
| current in place of the second read of phase.mValue | 177 instructions, 89.6%. |
| The step written out as 1, or a const int step | 161 instructions, 41.9%. |
| `float stepTime = step;` before the test (used, `// FAKEMATCH:`) | Identical, 178 instructions. |
