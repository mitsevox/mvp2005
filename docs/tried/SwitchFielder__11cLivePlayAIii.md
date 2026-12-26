# cLivePlayAI::SwitchFielder (0x80227564, GV4E69-rev0)

The source gives the target's 131 instructions in the target's order; only two saved registers differ. The target keeps
the object in r30 and the slot in r31; the source gives r31 and r30. `tools/match/trial.py` measured the forms below on
2026-12-22.

| Form | Measurement |
| --- | --- |
| Nested tests for each fallback slot (in the source) | 131 instructions, 67.9% alike (98.40% objdiff) |
| One test for -1 after another, not nested | 131 instructions, 67.9% alike |
| The chooser's answer in its own local, then copied to `slot` | 131 instructions, 67.9% alike |
| `previous` read before the ball test | 131 instructions, 61.8% alike |
| `previous` declared before the ball test, read inside it | 131 instructions, 67.9% alike |
| `previous` compared with `slot` instead of the member | 130 instructions, 62.1% alike |
| The selected slot read back from the member for the next call | 132 instructions, 61.6% alike |

GCC's register dump gives `slot` 15 references; it would need at least 16 to be allocated before the object. On
2026-12-26 a script also tried `const` on every local and parameter; the two registers stayed as they are.
