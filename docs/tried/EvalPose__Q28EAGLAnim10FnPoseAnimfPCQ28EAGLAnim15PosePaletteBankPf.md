# FnPoseAnim::EvalPose (0x803D4B60)

Blends two poses of a palette: it finds the keys around the time, then blends the positions and rotations of the
bones. Exact since 2026-12-31 through one labelled fake match, a second limit on the key that never acts. EA's own
form is still open. The target copies the last key's number (lhz r0; mr r6,r0) and the address of the frame numbers
(mr r5,r8) one after the other.

The percentages are from trial.py. Every row but the last leaves the second limit out.

| C++ form | GV4E69-rev0 |
| --- | --- |
| `key = Max(start, 0)`, Max with `const int&` | 331 instructions of 331, 99.7%. Only the two copies change places. |
| The same with the address of the frame numbers in a local | 330 instructions, 88.4%. |
| No limit, the address in a local | 329 instructions, 87.9%. |
| Max by value, or `if (start < 0) start = 0; key = start;` | 334 instructions, 74.6%. |
| No limit, `?:`, or `if (key < 0) key = 0;` alone | 333 instructions, 74.4%. |
| `Max(start, 0)`, then `if (key < 0) key = 0;` (used, `// FAKEMATCH:`) | Identical, 331 instructions. |
