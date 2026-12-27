# cLivePlayAI::GetLiveBallCatchPoint (0x801EA98C, GV4E69-rev0)

Exact since 2026-12-27 through one labelled fake match: `found` starts as the live play's `mInRundown`, a value that is
written over before anything reads it. EA's own form is still open. Without that value the source gives the target's 85
instructions, but in another order at the start: the target loads the shared live play into r6 and the ball and the scene
right after it, before the constants, and ours loads it into r5 and the ball after them. `tools/match/trial.py` measured
the forms below on 2026-12-25, without the value unless it is named.

| Form | Measurement |
| --- | --- |
| `ball` first, `late` as a const local, then `left` | 85 instructions, 76.5% alike (90.99% objdiff) |
| `ball`, `late` and `left` in the five other orders | 85 instructions, 76.5% alike with `late` before `left`, else 72.9% |
| The scene's ball instead of `mBall` | 85 instructions, 76.5% alike |
| `late` as a plain local | 85 instructions, 71.8% alike |
| `late` as a literal | 82 instructions, 55.1% alike |
| `mBall` each time instead of `ball` | 89 instructions, 54.0% alike |
| `found` as one expression with `&&` | 83 instructions, 50.0% alike |
| `found` started as false and set by an `if` | 83 instructions, 50.0% alike |
| `left` in the test | 83 instructions, 53.6% alike |
| `speed` in the test | 83 instructions, 51.2% alike |
| `found` set to the ball's holder first, then to the test of `left` (2026-12-26) | 85 instructions, 96.5% alike |
| The holder in a `bool` before `late` (2026-12-26) | 89 instructions, 86.2% alike |
| `found` set to `mInRundown` first, then to the test of `left` (2026-12-26) | identical (used, `// FAKEMATCH:`) |
| `found` set to `mUnk48` first, then to the test of `left` (2026-12-26) | identical |
| `found` set to false first, then to the test of `left` (2026-12-27) | 85 instructions, 76.5% alike |

What the identical forms show: GCC's scheduler works on one stretch of code between branches, and the target's order needs a
test before `late` whose result nobody uses. GCC removes such a test after it has put the instructions in order. `mInRundown`
and `mUnk48` give the same code, so nothing says what EA tested, or why.

On 2026-12-26 a script also tried 5,836 forms with inlines for the time left, the whole test, the ball, the scene and
the ball's holder, and 14,400 random rewrites. None beat those above.
