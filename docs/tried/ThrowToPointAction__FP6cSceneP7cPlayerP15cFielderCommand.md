# ThrowToPointAction (0x801E3AE8, GV4E69-rev0)

The source gives the target's 72 instructions in the target's order; only four saved registers differ. The target keeps
the first action in r29, the throw goal in r28, the command in r27 and the point's address in r26. The source gives r26,
r29, r28 and r27. `tools/match/trial.py` measured the forms below on 2026-12-21.

| Form | Measurement |
| --- | --- |
| Head and next action in two variables, one statement per setter (in the source) | 72 instructions, 73.6% alike (98.61% objdiff) |
| `first = action = TakePooledActions(2)`, then step `action`, as in the exact ThrowToPlayerAction | 73 instructions, 69.0% alike |
| Point and animation set in one chain from StartThrow | 68 instructions, 45.7% alike |
| The same chain passed straight to the direction setter, no goal local | 68 instructions, 35.7% alike |
| Point copied after the goal is started | 71 instructions, 55.9% alike |
| The fielder's two stores in the other order | 72 instructions, 65.3% alike |
| `action->mOwner` instead of `fielder` in the last call | 72 instructions, 69.4% alike |

GCC's register dump gives the head 6 references; it would need at least 8 to be allocated before the goal.
