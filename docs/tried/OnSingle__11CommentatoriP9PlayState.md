# Commentator::OnSingle (0x800503FC)

The batter reaches first base on a hit. The line depends on the kind of hit, the runs and how close the call
is.

| Form | Measured result |
| --- | --- |
| the kind of the out and the flag for a force in two locals (retained) | 99.87% objdiff, 235 instructions for 235, 97.0% |

Every instruction is there in the same order. The target keeps the kind in r30 and the flag in r31; the
retained form has them the other way round.
