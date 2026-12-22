# Private runner reset at 0x8025CF64

The reset clears the active runners, initial base state, assignments,
per-runner values and countdowns before reinitializing steals.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Grouped subobject calls and a single four-entry clear loop | 96.11667% objdiff. The zero store to +0x4BC moves ahead of the other word clears, and the indexed loop uses r11 rather than r10. |
| Clear +0x4BC before the flag mask or beside adjacent float +0x4C0 | 90.0% normalized on each. The store moves before the mask and float initialization. |
| Switch to a bottom-tested clear loop or chain the state and final word assignments | 91.7% normalized on each, with the same index-register difference. |
| Clear +0x4BC after the array loop | 73.3% normalized. The store moves across the loop, affecting its surrounding branch offsets. |

The grouped calls and four-entry loop are retained. The unit remains
`NonMatching` and the verified build uses the original body.

Exact (100% objdiff) with `cInjuryChecks` and `cBaseSnapshot` as base classes and the word at +0x4BC cleared in its place among the others.
