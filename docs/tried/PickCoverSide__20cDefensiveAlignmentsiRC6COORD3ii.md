# cDefensiveAlignments::PickCoverSide (0x801E7E00, GV4E69-rev0)

The source gives the target's 118 instructions. They differ in the first and third base case, in which of f0, f12 and
f13 hold the two distances and in when each is stored: the target loads the first operand of the subtraction for
`alongX` into f13 on both paths. `tools/match/trial.py` measured the forms below on 2026-12-22.

| Form | Measurement |
| --- | --- |
| Four conditional values, each testing for first base (in the source) | 118 instructions, 63.6% alike (93.52% objdiff) |
| `alongX` and `alongZ` as if and else assignments | 118 instructions, 63.6% alike |
| `margin` picked with the comparison the other way round, either arm | 118 instructions, 63.6% and 62.7% alike |
| `alongX` and `alongZ` testing for third base | 119 instructions, 74.3% alike |
| All four testing for third base | 119 instructions, 73.4% alike |
| Only `alongZ` testing for third base | 119 instructions, 74.3% alike |
| The third base subtraction written as a negation, for either distance | 118 instructions, 61.9% and 61.0% alike |
| The point's x and z read into locals first | 122 instructions, 53.3% alike |
| Distances for third base, negated in an `if` for first | 118 instructions, 62.7% alike |

The third-base test scores higher by alignment but adds a branch the target does not have.
