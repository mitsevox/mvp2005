# EntryPositionToMask (0x800459B0)

The target looks for the player among the team's closers, as `cInGameTeam::IsCloser` does, but with
the loop written out in the function.

| Form | Measured result |
| --- | --- |
| the loop with the count taken first (retained) | 99.20% objdiff, 138 instructions for 138; some registers differ, and the target copies the loop counter's 0 from `isCloser` (`mr r10,r8`) |
| the count read in the loop's condition | 140 for 138, 92.1% instruction similarity |
| `unsigned char` as the counter's type | 138 for 138, 85.5% |
| a call of `IsCloser` | 121 for 138, 57.9% |

About 60 forms were tried in all, the order of the locals among them.
