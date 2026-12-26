# cDefensiveAlignments::GetCutoffSpot (0x801E7478, GV4E69-rev0)

The source gives the target's 275 instructions, and all but two stand in the same place. Both differences are in the
first of the two `GetSide` tests: the target loads the 0.0 it compares with after the four coordinates, where ours loads
it before them, and one word of a copied point before that of another. The second test matches. Scores are from
`tools/match/trial.py` on 2026-12-26, each with that one change.

| Form | Score |
| --- | --- |
| `GetSide` takes two points by value and its result is compared with 0.0 (in the source) | 99.3% (99.19% objdiff) |
| A bool inline that compares the difference with 0.0 | 99.3% (99.04% objdiff) |
| The two points const, `GetSide`'s parameters const, or 0.0 on the left | 99.3% |
| `GetSide`'s factors swapped | 96.4% |
| The parameters the other way round, compared with `> 0.0f` | 88.7% |
| The difference in a local inside `GetSide` | 87.2%, 278 instructions |
| `third` starts at 2 and the last else dropped | 86.9% |
| The right side tested first, with `>= 0.0f` | 83.5%, 271 instructions |
| `GetSide` with references | 76.0%, 249 instructions |
| The first test in a bool local | 75.0%, 256 instructions |
| The first result in a float local | 34.1%, 276 instructions |
| The distance held within its limits by one conditional expression | 95.4%, 274 instructions |
