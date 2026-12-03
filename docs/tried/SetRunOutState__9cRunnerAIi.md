# Runner out state at 0x80257F3C

The current source uses the player movement bit to skip the base assignment. It clears the movement state after assigning a different base to an eligible runner. The runner AI saves the out-state word after reconciling slots 10 through 12.

| C++ form | GV4E69-rev0 result |
| --- | --- |
| Skip on the movement bit and clear the state with zero | 96.734695% in objdiff. The compiler tests the bit with a mask and reuses that zero for the clear. The target extracts the bit, compares it with zero and reuses the result of the extraction. |

The source stays comparison-only in the runner unit.
