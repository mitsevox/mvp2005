# GC_swizzle8 (GV4E69-rev0)

The byte copy at `0x803ECD10` packs 8-bit pixels into 8x4 tiles.

| Source form under the existing `-O2` | Objdiff |
| --- | ---: |
| Compute both row and column terms in the inner loop | 61.432434% |
| Precompute tile row, in-tile row and source row before the inner loop | 81.702705% |

Changing between for and while loops, signed and unsigned source row offsets, and separate source loads did not improve the indexed-load recovery. The best of these formulations had 38 instructions to the target's 37 and 40.0% strict instruction similarity. A scratch-only `-fno-strength-reduce` experiment gives 37 of 37 instructions in length and 91.89189% strict instruction similarity. The unit still uses the existing RealGraph flags.
