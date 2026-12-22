# cDefensiveAlignments::GetTrailSpot (0x801E78C4, GV4E69-rev0)

The source gives the target's 278 instructions, and all but two stand in the same place. Both differences are in the
first of the two `IsLeftOf` tests: the target reads the point's x before the line's, and loads the 0.0 it compares with
before the four coordinates, where ours loads it after the first multiplication. The second test matches. Scores are
from `tools/match/trial.py` on 2026-12-22, each with that one change.

| Form | Score |
| --- | --- |
| `IsLeftOf` takes two points by value and compares the difference with 0.0 (in the source) | 99.3% (99.05% objdiff) |
| Its parameters const, its result an int, 0.0 on the left, or two returns | 99.3% |
| The factors swapped, or the parameters the other way round | 96.4% |
| The two products compared with each other | 92.1%, 276 instructions |
| 0.0 in a const local | 85.5%, 279 instructions |
| The difference in a local | 85.2%, 281 instructions |
| The points by reference | 75.8%, 252 instructions |
| `CrossProduct` and its y | 71.2%, 309 instructions |
| The distance held within its limits by one conditional expression | 96.6%, 275 instructions |
