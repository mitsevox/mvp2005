# cSubstitutionMgr::RatePitching (0x801B333C)

The average of a pitcher's control over up to five pitches. The target loads the first three
values in another order.

| Form | GV4E69-rev0 result |
| --- | --- |
| `total` from the first value, `+=` for the second, `control` for the third | 92.38% objdiff, 82.0% in the trial compare. |
| `count` set first, or `control` set before the second value is added | The same as the first row. |
| The first two added in one expression | 78.3% in the trial compare, 59 instructions of 61. |
| No local for the third value | 73.7% in the trial compare, 53 of 61. |
| `total` starts at 0 | 65.6% in the trial compare. |
| A pointer to the values | 59.5% in the trial compare. |
| Five named locals | 38.7% in the trial compare. |
