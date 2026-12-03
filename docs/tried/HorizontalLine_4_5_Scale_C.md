# HorizontalLine_4_5_Scale_C

GV4E69-rev0, `0x803A00DC..0x803A01D4`, `src/vp6/scale.c`, pinned VP6 ProDG profile. The target uses four source pixels per group, takes one lookahead pixel at each interior seam, and copies the final source pixel to the fifth output of the last group.

The first left-to-right version computed the fifth output before advancing the source pointer. It scored 85.48% strict instruction agreement with 62 instructions against 62. Reading the first pair in the loop in the opposite order and advancing after fetching the lookahead gave 83.87% with the lookahead in the first pixel local. Using the second pixel local reached 88.71%.

The table records strict agreement percentages for the first interpolation inside the loop and the same interpolation in the final group. The named form computes the interpolation before storing the original pixel. The reversed form commutes the weighted operands. All compiled variants emitted 62 instructions.

| Loop form | Final group form | Lookahead in second pixel local | Lookahead in first pixel local | Lookahead in third pixel local |
| --- | --- | ---: | ---: | ---: |
| Direct | Direct | 88.71 | 83.87 | 74.19 |
| Direct | Named | 88.71 | 83.87 | 74.19 |
| Direct | Reversed | 85.48 | 82.26 | 70.97 |
| Named | Direct | 88.71 | 83.87 | 74.19 |
| Named | Named | 88.71 | 77.42 | 74.19 |
| Named | Reversed | 88.71 | 85.48 | 80.65 |
| Reversed | Direct | 88.71 | 85.48 | 77.42 |
| Reversed | Named | 88.71 | 85.48 | 77.42 |
| Reversed | Reversed | 85.48 | 82.26 | 70.97 |

The retained direct form scores 92.83871% in objdiff. The first input pair still gets different registers and a different load and multiply schedule in both the loop and the final group. The original function remains linked.
