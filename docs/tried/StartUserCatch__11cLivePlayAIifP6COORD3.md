# cLivePlayAI::StartUserCatch (0x80227B14, GV4E69-rev0)

The source gives the target's 185 instructions. One stands in another place: for the call of `QueueTask49` the target
loads the last argument, 4, first, and the source loads it last. `tools/match/trial.py` measured the forms below on
2026-12-25.

| Form | Measurement |
| --- | --- |
| `QueueTask49(point, 3, 4)` (in the source) | 185 instructions, 99.5% alike (98.92% objdiff) |
| 4 in a local, set right before the call or before `margin` | 185 instructions, 99.5% alike |
| `assisted ? 4 : 3` in the call | 185 instructions, 99.5% alike |
| The fielder selected before the time is set | 185 instructions, 96.8% alike |
| 4 in a local that is set with `assist` | 187 instructions, 87.1% alike |
| The situation's point in the call | 186 instructions, 84.6% alike |
