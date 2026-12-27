# cGeneralRotationWarp::Apply (0x802A3974)

**Exact only through a fake match, 2026-12-27, animation lane:** `char unused[0x220]`, which nothing
uses. Without it: 99.7% (objdiff), 69.2% alike (trial.py), 13 instructions of 13, and every one the
same but for the size of the frame. The target takes 0x220 bytes more stack and never touches them.

**What it means:** EA's function had local objects whose use the compiler removed, 0x220 bytes with the
temporaries. A `cChooseTarget` or a `cAnimationState` with a constructor in code that runs would leave
instructions behind, so they were plain structures, an array, or locals of code that never runs.

**Tried** (the frame each gives; the target's is 0x228):

| Form | Frame |
| --- | --- |
| the call alone | 0x8 |
| `char unused[0x220]`, or `COORD4 unused[34]` | 0x228 |
| behind `if (false)`: a `cSceneObject` turned by `mDirection` | 0xB0 |
| the body of `cHeadingWarp::Apply` with `mDirection`, by how it is adapted | 0xE8 to 0x100 |
| the body's movement since the last frame (two `cSceneObject` from `GetMovement`) | 0x148 |
| the same two, and the way between them added to the player's position | 0x178 |
| the same two, and the way turned by a third `cSceneObject` with `mDirection`, then added | 0x228 |
| that last form with the way as a `COORD4` | 0x240 |

The seventh form is what a warp of this name could have done, cut off with `if (false)` or an early
`return`, and both give the target's bytes. The size is all that speaks for it: four of twenty forms
with code that never runs came to that size. It is not in the source, because it would claim something
about the game that nothing shows.

**To replace the fake line:** another EA game of the time with this class and a body that runs.
