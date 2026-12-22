# GetSwingSpeedForAngle

| Form | GV4E69-rev0 result |
| --- | --- |
| Local array of 25 angle/speed pairs, indexed search, low-speed product added to the high-speed interpolation term | 85.52631% objdiff and 81.1% instruction likeness. |
| Same table and search with interpolation addends ordered to fuse the high-speed term as in retail | 92.47369% objdiff and 88.4% instruction likeness. |
| Explicit first-key guard followed by a do-while search, or a while loop with a manual index increment | 88.4% instruction likeness and 95 target-sized instructions for each. |
| Explicit first-key guard followed by a for loop beginning at the second key | 84.1% instruction likeness, 100 instead of 95 instructions. |
| Same search with a `short` index and no byte index beside it | 94.7% by trial.py, with a sign extension the target does not have. |
| Same search as an inline finder, or with an unsigned or short index | 88.4% to 90.5% instruction likeness; the byte index still advances beside the record index. |

| `lower` zeroed at the top beside `upper`, and `i` declared in the `for` | 98.9% instruction likeness, 95 instructions. |

Those variants let the compiler's loop strength reduction advance a byte index alongside the record
index. The target scales the record index at every lookup.

Exact (100% objdiff) with `upper`, `lower` and `i` all set to 0 at the top and the `for` setting `i`
to 0 again. The second zero becomes a copy between registers ahead of the loop, and with it the
compiler leaves the index alone.
