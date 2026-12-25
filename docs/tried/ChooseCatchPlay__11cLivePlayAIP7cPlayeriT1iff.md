# cLivePlayAI::ChooseCatchPlay (0x8021693C, GV4E69-rev0)

The source gives 84 of the target's 85 instructions. For a throw with no base, the target branches around `play = 8`
(`bne`, `li r3,8`, `b` to the end). The source sets r3 to 8 first and then branches to the end when the slots are the
same (`li r3,8`, `beq`). The rest is the same. `tools/match/trial.py` measured the forms below on 2026-12-25.

| Form | Measurement |
| --- | --- |
| 8 in the first arm, the call and 1 in the else (in the source) | 84 instructions, 79.3% alike (98.12% objdiff) |
| The test turned round, with 8 in the else: the right count, but the two arms trade places | 85 instructions, 96.5% alike |
| 8 and 1 returned at once | 85 instructions, 92.9% alike |
| 8 returned, 1 assigned | 85 instructions, 92.9% alike |
| `play = 1` before the test | 86 instructions, 87.7% alike |
| The additional slot compared with the catcher's, 1 either way | 84 instructions, 79.3% alike |
| The comparison in a bool, set directly or by an `if` | 84 instructions, 79.3% alike |
| `play` starts at 4 | 86 instructions, 78.4% alike |
| `play = 8` before the test | 85 instructions, 68.2% alike |
| `play` by a conditional, then the call | 87 instructions, 60.5% alike |
| Without the call of `GetAdditionalFielderSlot` | 83 instructions, 58.3% alike |
| The catcher's slot in a local | 83 instructions, 57.1% alike |
