# cBullpenAI::RefreshPitchersForSide (0x801769A8)

The side selects two adjacent bullpen pairs. The lead actor's slot and animation
word determine the order in which those pairs are assigned. A missing lead actor
clears both. Reusing an unchanged actor avoids clearing that pair's current work.

| Form | Measured result |
| --- | --- |
| Early exit for an empty lead actor, with direct pitcher field comparisons | 65.09091% objdiff |
| Present actor branch first, with the team pair's pitcher getter | 99.48052% objdiff, 89.6% normalized instruction similarity |

The retained candidate has the retail instruction count. The initial pair and
animation flag occupy different registers from the target.
