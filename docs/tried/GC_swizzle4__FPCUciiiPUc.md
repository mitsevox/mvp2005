# GC_swizzle4 (GV4E69-rev0)

The byte copy at `0x803ECDA4` packs two 4-bit pixels at a time into 8x8 tiles.

| Source form under the existing `-O2` | Objdiff |
| --- | ---: |
| Compute both row and column terms in the inner loop | 55.07317% |
| Compute the row terms before the inner loop | 69.70731% |
| Reuse the width parameter after rounding the row up to a whole byte | 77.63415% |

The remaining discrepancy follows the source-pointer update shared by the other depth loops. A scratch-only `-fno-strength-reduce` experiment gives 41 of 41 instructions in length and 92.68293% strict instruction similarity. The unit still uses the existing RealGraph flags.
