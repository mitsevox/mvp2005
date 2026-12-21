# cPlayer::RollDive (0x8024D708)

**98.0% (trial comparison; report 96.08%), 2026-12-21, player lane.** Same 102 instructions. What is
left is the order of three argument set-ups before the call of BlendTuningValues: the target loads
the setting's number into r4, then reads the highest scale, then moves the lowest; ours goes the
other way round.

| Source form | Trial instructions | Normalized trial similarity |
| --- | ---: | ---: |
| `const float lowest`, the highest scales in a local array, a roll local (committed) | 102 / 102 | 98.0% |
| the lowest scale written as 0.0f in the call | 97 / 102 | 67.3% |
| the roll compared directly | 100 / 102 | 96.0% |
