# GetMoundHeight at 0x8018469C

Ours loads the mound's radius for `radius` a few instructions sooner than the target. The
registers and the instructions around it move with that load; the rest agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| `radius` as the last of the inputs, before the differences (in the source) | 476 / 476 | 92.4% |
| `radius` declared after `b` | 476 / 476 | 90.5% |
| `b` from the two differences already kept | 476 / 476 | 87.2% |
| `radius` declared first | 476 / 476 | 84.2% |
| `radius` as a `const float` | 476 / 476 | 83.6% |
| Direction from `Scale` instead of `ScaleBy` | 491 / 476 | 80.0% |
| No local for the radius | 473 / 476 | 79.5% |
| Centre through a reference | 469 / 476 | 52.7% |
| The three sizes as plain constants, not statics | 480 / 476 | 40.0% |

Measured again on 2026-12-26, the form in the source is 97.7% alike. With the radius read through an
inline that takes it by reference it is 98.3%, still not the target's order. Some thousands of other
forms, with the crossing of the circle in an inline of its own and with emptied checks, gave no more.

`ai_all.cpp` remains `NonMatching` and links the original code.
