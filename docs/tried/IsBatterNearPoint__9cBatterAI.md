# cBatterAI::IsBatterNearPoint (0x801C4C3C)

The sole caller at 0x801C400C checks proximity to the middle stored point. A missing batter
returns false. The routine subtracts all three components of the stored point from the
batter's position and compares the horizontal length with the 180.0 literal.

| Form | GV4E69-rev0 result |
| --- | --- |
| Aggregate initialization and direct horizontal-length expression | 63.800 percent objdiff. The compiler adds a memset. |
| Assign the three components and pass the offset to the same length helper as the 0x801CEB34 distance test | 78.460 percent objdiff. |

The live target copy uses sp+48 for the subtraction and sp+16 for its horizontal-length
input. The source uses sp+32 for the first of those and differs in the choice of base
register for the three loads. The original code stays linked.

Exact (100% objdiff) with `FlatLength(Subtract(position, GetUsualBoxPlace())) < radius` inside the batter test.
