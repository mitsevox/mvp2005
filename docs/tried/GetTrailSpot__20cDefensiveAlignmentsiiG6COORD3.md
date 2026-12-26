# cDefensiveAlignments::GetTrailSpot (0x801E78C4, GV4E69-rev0)

The source gives the target's 278 instructions, and all but two stand in the same place. Both differences are in the
first of the two `GetSide` tests: the target loads the 0.0 it compares with after the four coordinates, where ours loads
it before them, and one word of a copied point before that of another. The second test matches. Scores are from
`tools/match/trial.py` on 2026-12-26, each with that one change.

| Form | Score |
| --- | --- |
| `GetSide` takes two points by value and its result is compared with 0.0 (in the source) | 99.3% (99.20% objdiff) |
| A bool inline that compares the difference with 0.0 | 99.3% (99.05% objdiff) |
| The two points const, `GetSide`'s parameters const, or 0.0 on the left | 99.3% |
| `GetSide`'s factors swapped | 96.4% |
| `third` starts at 2 and the last else dropped | 92.1% |
| The parameters the other way round, compared with `> 0.0f` | 88.8% |
| The difference in a local inside `GetSide` | 87.7%, 281 instructions |
| The right side tested first, with `>= 0.0f` | 84.1%, 274 instructions |
| The distance kept in a local and held within its limits by one conditional expression | 80.2%, 268 instructions |
| `GetSide` with references | 77.4%, 252 instructions |
| The first test in a bool local | 76.4%, 259 instructions |
| The first result in a float local | 34.1%, 279 instructions |
