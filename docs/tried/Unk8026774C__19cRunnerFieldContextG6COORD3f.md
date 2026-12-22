# Horizontal distance check at 0x8026774C

The target compares squared horizontal distance from the coordinate at 0x805DBA34 with the squared range scaled by 144. The caller supplies a position by address and a floating range.

| C++ form | GV4E69-rev0 |
| --- | --- |
| Named X and Z deltas, then compare the squared quantities | 45.05% objdiff, 26 compiled instructions against 22. The named deltas are stored and reloaded under the existing float-store profile. The target instead keeps both deltas in registers and interleaves its coordinate and range loads. |
| Direct X and Z squares, with the horizontal result on the left and `(distance * 144.0f) * distance` on the right | 90.90909% objdiff and 21 of 22 normalized instructions in order. The final compare, the calculations and the literal accesses otherwise agree. The high half of the reference address loads one instruction before the float argument spill, which reverses those instructions relative to retail. |
| Direct squares with the scaled factor grouped on the right of the first range operand | 18 of 22 normalized instructions in order. The compiler swaps the registers used for the range and its conversion factor. |
| Put the scaled range on the left of the comparison | 14 of 22 normalized instructions in order. The compiler reverses the operands used by the comparison and rearranges the preceding loads and multiplies. |

The original remains linked through the NonMatching runner unit.

Exact (100% objdiff) with the inline `GroundDistanceSquared` of the position and `kMoundPosition`, now defined in the same object.
