# cBatterAI::GetBoxPlaceOffset (0x801CEB34)

The body returns zero without a current batter. Otherwise it measures the horizontal
length of the batter's +0x320 vector and of the point obtained through 0x801C34D0,
then subtracts the first length from the second.

| Form | GV4E69-rev0 result |
| --- | --- |
| Assign both points to the same local and spell out the two square roots | 70.977 percent objdiff. |
| Use the same by-value horizontal-length helper for both points | 83.886 percent objdiff. |

The target passes the same stack slot to both distance operations. The source still
reserves separate temporary slots.

Exact (100% objdiff) with `FlatLength` of an inline getter that returns the player vector by value.
