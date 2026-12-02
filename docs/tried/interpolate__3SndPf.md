# Snd::interpolate (GV4E69-rev0)

The routine reconstructs the even samples of an MT speech block from the three pairs of odd neighbors.

| Form | Measurement |
| --- | --- |
| Compute the three symmetric sums directly from the current sample pointer | 99.46% objdiff, 26 instructions. The computed base uses the opposite add operand order and the four independent taps at offsets -12, -4, 4, and 12 load in a different order. |

The three target weights and sample stride agree.
