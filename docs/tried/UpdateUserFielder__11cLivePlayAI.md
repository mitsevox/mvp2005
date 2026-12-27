# cLivePlayAI::UpdateUserFielder (0x80228C1C, GV4E69-rev0)

Exact since 2026-12-27 through one labelled fake match: a `bool` for the catcher's slot, which nothing reads. EA's own
form is still open. Without it the source gives the target's 384 instructions, and one stands in another place: the
comparison of the fielder's slot with the catcher's, which the target makes among the statements that advance the two
times (0x80228D0C) and the plain source makes right before its branch. `tools/match/trial.py` measured the forms below on
2026-12-25.

| Form | Measurement |
| --- | --- |
| The catcher tested last in the condition | 384 instructions, 99.5% alike (99.32% objdiff) |
| The catcher tested third, or in an `if` of its own inside | 384 instructions, 99.5% alike |
| The two times advanced in the other order | 384 instructions, 99.5% alike |
| The catcher tested first | 384 instructions, 97.1% alike |
| The catcher's test in a `bool`, set before the times or after them | 387 instructions, 88.5% alike |
| The time step in a local | 386 instructions, 80.3% alike |
| `bool isCatcher = slot == INFIELD_CATCHER;` before the times, which nothing reads | identical, 2026-12-26 (used, `// FAKEMATCH:`) |

The target probably worked the test out early and read it later, but no form that reads it has been found.
