# Commentator::SayDoubleSteal (0x8004B6BC)

Two runners steal at once: the one who goes to second and the one who goes to third are told apart by their
bases, and the line says which of them is out.

| Form | Measured result |
| --- | --- |
| `third` and then `second` set in two branches from four locals (retained) | 98.15% objdiff, 72 instructions for 73, 70.3% |
| `second` before `third` | 98.15% objdiff, 72 for 73, 69.0% |
| the players read in the branches, without locals | 72 for 73, 59.3% |

The target puts the two runners in r3 and r4 with two moves in one of the branches, where the retained form
needs one move, and its registers are other ones.
