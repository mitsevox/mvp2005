# FinishArgument at 0x8017D298

The target loads 0.0 into f31 before it raises the event and keeps it across the three calls,
until it clears the argument's heat at 0x8017D350. Ours loads it after the last call, so it saves
no floating-point register and its frame is 8 bytes smaller.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Heat and side cleared at the end (in the source) | 54 / 56 | 74.5% |
| Heat cleared before the event as well | 57 / 56 | 77.9% |
| 0.0 in a local declared after the event record | 56 / 56 | 76.8% |
| 0.0 in a local declared after the record is filled | 57 / 56 | 69.0% |
| 0.0 in a local declared first | 56 / 56 | 66.1% |
| Record filled member by member | 55 / 56 | 55.9% |
| The two results kept in locals to the end | 55 / 56 | 52.3% |
| Side kept in a local | 54 / 56 | 47.3% |
| Side cleared before the heat | 54 / 56 | 74.5% |

A local that only holds 0.0, or a second clear, has no reason to be in the code, so neither is
kept. `ai_all.cpp` remains `NonMatching` and links the original code.
