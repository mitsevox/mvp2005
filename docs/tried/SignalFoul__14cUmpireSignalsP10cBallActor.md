# SignalFoul at 0x801C0134

The target loads both x and z of the ball before the first branch; ours loads z after it. The rest
agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Test of x with the test of z inside (in the source) | 44 / 44 | 90.9% |
| One condition for each side | 46 / 44 | 75.6% |
| Test of z kept in a flag | 46 / 44 | 75.6% |
| Both tests joined with `&` | 49 / 44 | 75.3% |
| The right side tested again for z, with the same call in both arms | 46 / 44 | 62.2% |
| x and z passed to an inline for the left side | 54 / 44 | 53.1% |
| x and z in `float` locals | 48 / 44 | 67.4% |
| Right side tested first | 45 / 44 | 69.7% |
| x and z in `const float` locals | 48 / 44 | 67.4% |
| Position as a reference | 37 / 44 | 44.4% |

An emptied inline that takes `position.z > 0.0f` by `const bool&` after the copy of the position is
identical; by value it gives 86.4%. It was not taken (Hostile review of #503): it checks what the next lines test, and
nothing in the binary shows it. The empty `DrawDebugSphere` in its place gives 70.1% at best.

`ai_all.cpp` remains `NonMatching` and links the original code.
