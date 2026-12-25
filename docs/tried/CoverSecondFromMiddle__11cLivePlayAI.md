# cLivePlayAI::CoverSecondFromMiddle (0x80214040, GV4E69-rev0)

The source gives the target's 162 instructions. A few loads stand in another order around the inlined `IsLeftOf`: the
target loads the 17 feet of `near` after the copies of the two points and stores it before the comparison, and the
source loads it earlier. `tools/match/trial.py` measured the forms below on 2026-12-25.

| Form | Measurement |
| --- | --- |
| `left` and then `near` (in the source) | 162 instructions, 96.3% alike (93.56% objdiff) |
| `left` set by an `if` | 162 instructions, 96.3% alike |
| `IsLeftOf` with an `if` and two returns | 162 instructions, 96.3% alike |
| `cover == -1` tested in the first `if` too | 162 instructions, 96.3% alike |
| `left` without `== 1` | 162 instructions, 95.1% alike |
| `IsLeftOf` with a local for the cross product | 164 instructions, 86.5% alike |
| `near` before `left` | 162 instructions, 85.8% alike |
| `near` as a literal | 161 instructions, 84.8% alike |
| `near` at the top of the function | 164 instructions, 84.7% alike |
| `cover` and `backup` set right before or right after `left` | 162 instructions, 84.0% alike |
| `near` as a plain local | 163 instructions, 83.7% alike |
| `IsLeftOf` with references | 148 instructions, 70.3% alike |
| The situation's point passed on without a copy | 153 instructions, 68.6% alike |
| `IsLeftOf` called where `left` is tested | 160 instructions, 64.6% alike |
| `point` before `middle` | 160 instructions, 57.8% alike |
| `middle` from `MakeCoords` | 173 instructions, 57.3% alike |
