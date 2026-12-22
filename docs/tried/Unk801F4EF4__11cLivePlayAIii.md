# cLivePlayAI::Unk801F4EF4 (0x801F4EF4, GV4E69-rev0)

The source gives the target's 46 instructions. The difference is in registers: the target keeps the ball in r7 and the
address of the fielders in r8, and forms that address before it scales the slot; the source gives r8 and r11, and scales
the slot first. Scores are instruction similarity against the target, from compiling the whole unit with each form on
2026-12-22.

| Form | Score |
| --- | --- |
| One condition with GetDefender (in the source) | 80.4% |
| `mDefenders[]` for either player or both | 80.4% |
| The same tests in two nested ifs, or a local pointer to the fielders | 80.4% |
| The fielders on the left of the comparisons | 78.3% |
| The covering slot read before the ball | 65.2% |
| The ball from the live play's own pointer instead of the scene's | 59.3% |
| `*(mDefenders + slot)` for both players | 58.1% |
| Both players in locals | 52.7% |
