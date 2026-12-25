# FieldingPredictor::PredictBall (0x80206B08, GV4E69-rev0)

The source gives the target's 1022 instructions. One stands in another place: when the point where the ball comes down
to six feet is copied into the predictions, the target loads its z (0x8020725C) before its y (0x80207260), and the
source loads y first. The copies of the other points match. `tools/match/trial.py` measured the forms below on
2026-12-25; the first four are other ways to write the code around that copy.

| Form | Measurement |
| --- | --- |
| Each arm copies the point and sets the time (in the source) | 1022 instructions, 99.9% alike |
| The arms the other way round, with the test turned | 1021 instructions, 94.9% alike |
| The time limited first, then one copy for both | 1016 instructions, 95.2% alike |
| The point in a local in the first arm, the second, or both | 1030, 1030 and 1020 instructions, 95.1%, 94.6% and 94.9% alike |
| The rest of the ball's path in a local of the second arm | 1032 instructions, 94.1% alike |
| `lowTime` declared before `highTime` | 1022 instructions, 97.1% alike |
| `mFlightTime` read from the ball without its getter | 1022 instructions, 99.8% alike |
| `near` declared before the distance to the wall | 1022 instructions, 98.2% alike |
| The spot's point in a local of its own | 1022 instructions, 99.0% alike |
