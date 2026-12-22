# CPU recent pitch history and mix adjustment (0x801D67DC)

| Form | GV4E69-rev0 result |
| --- | --- |
| Separate positive and equal displacement comparisons, with zero-based copy loop | 89.61806% objdiff, 149 instructions versus 144 |
| Target's inclusive comparison and equality fallback, with the copy loop starting at the next entry | 99.826385% objdiff, 144 instructions |
| Separate or combined loop-index declarations and a capacity derived from the array size | 95.1% by trial.py, equal to the retained form in the focused comparison |
| Decrement the count on overflow instead of restoring the capacity | 94.1% by trial.py, 145 instructions |

The inclusive comparison also preserves the retail handling of unordered displacement. The
remaining differences in the focused comparison are register choices for loop initialization
and restoring the history size.

Exact (100% objdiff) with one `int i` declared at the top and used by both loops. A loop index of its
own in each gives the same 144 instructions with registers swapped (96.5% by trial.py).
