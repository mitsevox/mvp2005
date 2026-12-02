# GC_swizzle32 (GV4E69-rev0)

The byte copy at `0x803ECBD0` separates AR and GB into the two halves of each GX tile.

| Source form under the existing `-O2` | Objdiff |
| --- | ---: |
| Compute both row and column terms in the inner loop | 59.642857% |
| Compute the row terms before the inner loop | 60.714287% |
| Reuse the width parameter for the byte width and index by byte within each tile | 77.5% |

The last form preserves the outer row setup and the split-channel destination. ProDG strength-reduces the source address into a pointer step, where the target adds two integer offsets and uses an indexed source load. A scratch-only `-fno-strength-reduce` experiment gives 42 of 42 instructions in length and 95.23810% strict instruction similarity. The unit still uses the existing RealGraph flags.
