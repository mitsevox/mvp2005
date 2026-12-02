# cBatterAIUnkE0::HasTargetBase (0x801D87FC)

The runner-state check requires the state word to equal 1 and the target flag to be set.
It returns whether the batter's destination base is assigned.

| Form | GV4E69-rev0 result |
| --- | --- |
| Local Boolean result with direct != -1 comparison after the state and flag checks | 88.3333% objdiff, 25 instructions against 24 in the single-function trial. |
| Unsigned comparison or explicit branches assigning 0 and 1 | 25 instructions against 24, 77.6% alike in the single-function trial. |

Retail lowers the sentinel check via subtract/carry, where all these forms branch.
