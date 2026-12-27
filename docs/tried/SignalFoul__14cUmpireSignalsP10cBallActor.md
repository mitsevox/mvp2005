# SignalFoul at 0x801C0134

**In the source: a labelled fake match, identical.** `const bool& isInFront = position.z > 0.0f;` after
the copy of the position, which nothing reads. EA's own form is still wanted.

The target loads both x and z of the ball before the first branch; the plain forms load z after it. The
rest agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Test of x with the test of z inside | 44 / 44 | 90.9% |
| One condition for each side | 46 / 44 | 75.6% |
| Test of z kept in a flag | 46 / 44 | 75.6% |
| Both tests joined with `&` | 49 / 44 | 75.3% |
| The right side tested again for z, with the same call in both arms | 46 / 44 | 62.2% |
| x and z passed to an inline for the left side | 54 / 44 | 53.1% |
| x and z in `float` locals | 48 / 44 | 67.4% |
| Right side tested first | 45 / 44 | 69.7% |
| x and z in `const float` locals | 48 / 44 | 67.4% |
| Position as a reference | 37 / 44 | 44.4% |

An emptied inline that takes `position.z > 0.0f` by `const bool&` in the place of the local is identical
too; by value it gives 86.4%. The empty `DrawDebugSphere` in its place gives 70.1% at best.
