# cDefensiveAlignments::GetCutoffSpot (0x801E7478, GV4E69-rev0)

The source gives the target's 275 instructions, and all but two stand in the same place. Both differences are in the
first of the two `IsLeftOf` tests: the target reads the point's x before the line's, and loads the 0.0 it compares with
before the four coordinates, where ours loads it after the first multiplication. The second test matches. Scores are
from `tools/match/trial.py` on 2026-12-22, each with that one change.

| Form | Score |
| --- | --- |
| `IsLeftOf` takes two points by value and compares the difference with 0.0 (in the source) | 99.3% (99.04% objdiff) |
| Its parameters const, its result an int, 0.0 on the left, or two returns | 99.3% |
| The factors swapped, or the parameters the other way round | 96.4% |
| The two products compared with each other | 91.6%, 273 instructions |
| 0.0 in a const local | 84.9%, 276 instructions |
| The difference in a local | 84.6%, 278 instructions |
| The points by reference | 74.4%, 249 instructions |
| `CrossProduct` and its y | 70.9%, 306 instructions |
| The distance held within its limits by one conditional expression | 95.4%, 274 instructions |
