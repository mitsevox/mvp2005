# GetSwingSpeedForAngle

| Form | GV4E69-rev0 result |
| --- | --- |
| Local array of 25 angle/speed pairs, indexed search, low-speed product added to the high-speed interpolation term | 85.52631% objdiff and 81.1% instruction likeness. |
| Same table and search with interpolation addends ordered to fuse the high-speed term as in retail | 92.47369% objdiff and 88.4% instruction likeness. |
| Explicit first-key guard followed by a do-while search, or a while loop with a manual index increment | 88.4% instruction likeness and 95 target-sized instructions for each. |
| Explicit first-key guard followed by a for loop beginning at the second key | 84.1% instruction likeness, 100 instead of 95 instructions. |
| Same search with a `short` index and no byte index beside it | 94.7% by trial.py, with a sign extension the target does not have. |
| Same search as an inline finder, or with an unsigned or short index | 88.4% to 90.5% instruction likeness; the byte index still advances beside the record index. |

All variants copy the retail pairs. The surviving gap in the measured source is
the compiler's loop strength reduction, which advances a byte index alongside
the record index. Retail scales the record index at every lookup.
