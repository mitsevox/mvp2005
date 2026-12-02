# GC_swizzle16 (GV4E69-rev0)

The byte copy at `0x803ECC78` packs 16-bit pixels into 4x4 tiles.

| Source form under the existing `-O2` | Objdiff |
| --- | ---: |
| Compute both row and column terms in the inner loop | 55.736843% |
| Compute the row terms before the inner loop | 62.842106% |
| Reuse the width parameter for the byte width | 77.052635% |

The target uses an indexed source load; the compiler advances a source pointer and assigns the live registers differently. A scratch-only `-fno-strength-reduce` experiment gives 38 of 38 instructions in length and 92.10526% strict instruction similarity. The unit still uses the existing RealGraph flags.
