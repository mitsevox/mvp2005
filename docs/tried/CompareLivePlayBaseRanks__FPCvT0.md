# `CompareLivePlayBaseRanks__FPCvT0`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielder profile.

| Shape | Objdiff |
| --- | ---: |
| Return -1 for negative and the ordered positive comparison otherwise | 88.7% |
| Branch first on the nonnegative range, then return 1 or 0 | 68.8% |

Both forms use the sign of the same 32-bit subtraction. The retained
version preloads -1 and returns conditionally, while retail branches to the
negative return at the end. Casting before subtraction preserves the
wrapping arithmetic shown by the retail `subf.`.
