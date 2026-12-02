# Horizontal distance check at 0x8026774C

The target compares squared horizontal distance from the coordinate at 0x805DBA34 with the squared range scaled by 144. The caller supplies a position by address and a floating range.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Named X and Z deltas, then compare the squared quantities | 45.05% objdiff, 26 compiled instructions against 22. The named deltas are stored and reloaded under the existing float-store profile. The target instead keeps both deltas in registers and interleaves its coordinate and range loads. |

The original remains linked through the NonMatching runner unit.
