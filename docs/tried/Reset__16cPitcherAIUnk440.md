# cPitcherAIUnk440::Reset (0x80237734)

The target clears the parent's first word and the list's index arrays, then gives
the list two bounds, (0.4, 0.4) and (1.0, 1.0), along with its owner. It clears
the last integer and sets the last float to 1.0.

Trials with the pinned `pitcher_all.cpp` flags in `tools/match/trial.py`:

| Source | Instructions / 48 target | Similarity |
| --- | ---: | ---: |
| Aggregate initializers and direct float literals | 36 | 21.4% |
| Each vector initialized through its two components | 40 | 34.1% |
| Named constant sizes used for the aggregate initializers and the final float store | 42 | 20.0% |

The component assignments stay in source. The target uses a 0x50-byte frame
to form and copy the two vectors before the SetBounds call. Its 1.0 stays in
f31 across that call for the final store. The trials still build different
stack copies and reload 1.0 after the call.

Exact (100% objdiff) with both bounds built by `PitchZoneCorner` in the `SetBounds` call and `mUnk2E8` set before `mUnk2EC`.
