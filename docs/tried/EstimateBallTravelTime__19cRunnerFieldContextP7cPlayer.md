# Ball travel estimate at 0x80266EF4

The fielding context estimates travel from the ball's speed and the horizontal distance between the player and the ball, adding the observed 1.0f allowance.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Reuse the vector temporary for player position and use a conditional speed division | 85.508194% objdiff. The frame is 56 bytes instead of 64; the coordinate copy and temporary order differ. |

The runner unit remains NonMatching.

Exact (100% objdiff) with the position copied to a local, the distance and the time in locals, and the allowance in a local of its own.
