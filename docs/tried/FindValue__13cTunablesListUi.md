# Look up a value across the tuning tables

The routine checks the primary, secondary, fallback and default tables in that order. The results `-1` and `0` both allow the next table to be tried. The final raw value is returned even when all tables miss.

The retained source uses one test for the two miss values at each fallback. ProDG combines each pair of comparisons into an unsigned range test. This emits 45 instructions against the original 48, scores 85.10416% in the full objdiff report, and has 58.1% standalone instruction-line similarity. Repeating the fallback call in separate branches produced all 48 original instructions, with no independent source reason to repeat the call. The retail body remains linked.
