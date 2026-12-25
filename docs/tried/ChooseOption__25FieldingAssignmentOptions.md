# FieldingAssignmentOptions::ChooseOption (0x801FA250, GV4E69-rev0)

The source gives the target's 259 instructions. Two neighbours are swapped where `point` is copied for `IsLeftOf`: the
target loads the 0.0 before the point's x, and ours after it. `tools/match/trial.py` measured the forms below on
2026-12-25.

| Form | Measurement |
| --- | --- |
| `IsOutsideFoulLines` and `count > 2` in one `if` inside that of `IsLeftOf`, `margin` as a const local (in the source) | 259 instructions, 99.6% alike (99.23% objdiff) |
| An `if` for each of those three tests | 259 instructions, 99.6% alike |
| `line` const, or `found` as an int | 259 instructions, 99.6% alike |
| The three tests before the first swap joined with `&&` | 264 instructions, 90.6% alike |
| `IsLeftOf` and `IsOutsideFoulLines` in one `if`, `count > 2` in its own | 263 instructions, 94.6% alike |
| The two tests of `far` and `near` as one | 253 instructions, 91.0% alike |
| `first` returned instead of `Get(0)` | 259 instructions, 97.3% alike |
| `margin` as a plain local | 260 instructions, 96.3% alike |
| `margin` as a literal | 258 instructions, 92.8% alike |
| `point` without its start | 250 instructions, 88.0% alike |
| `GetLineupPlayer` for the two players | 265 instructions, 83.2% alike |
| `IsOutsideFoulLines` without `== 1` | 259 instructions, 98.8% alike |
