# cBatterAI::HasBatterPad (0x801C4128)

The scene lookup for the batting side returns the sentinel -1 for an unassigned controller.
The comparison stays against that sentinel. The full return type of that lookup remains open.

| Form | GV4E69-rev0 result |
| --- | --- |
| Return the comparison against the existing declaration's pointer sentinel | 78.4615% objdiff, 14 instructions against 13 in the single-function trial. |
| Compare after converting the return to an integer or use an explicit ternary | 14 instructions against 13, 74.1% alike in the single-function trial. |

The retail subtract/carry sequence avoids the compare branch in those forms.
