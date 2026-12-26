# FieldingPredictor::IsWinningRun (0x8020593C, GV4E69-rev0)

The source gives the target's 64 instructions in the target's order. One scratch register differs: the target scales the
slot into r11 to look the player up, and the source into r0. `tools/match/trial.py` measured the forms below on
2026-12-23.

| Form | Measurement |
| --- | --- |
| The scene in a local, one condition at the end (in the source) | 64 instructions, 96.9% alike (99.84% objdiff) |
| The scene from an accessor, as a reference, or read again for the lookup | 64 instructions, 96.9% alike |
| The player, or the player's club, in a local | 64 instructions, 96.9% alike |
| The lookup through an inline member of the live play | 64 instructions, 96.9% alike |
| `inning` before `innings` | 64 instructions, 96.9% alike |
| `home` without `== true` | 64 instructions, 93.8% alike |
| The condition returned directly, or through a result local | 64 instructions, 85.9% alike |
| One nested test for slot -1 instead of an early return | 62 instructions, 82.5% alike |
| The game state read from the scene each time | 65 instructions, 68.2% alike |
| The game state or the backend in a local from the start | 63 instructions, 64.6% alike |
| `mPlayers[slot]` without the range test | 59 instructions, 47.2% alike |
| No local for the scene | 66 instructions, 38.5% alike |
| `home` worked out last | 63 instructions, 37.8% alike |

On 2026-12-26 a script tried `const` on every local and the parameter, and 1,371 forms with the scene as a pointer, a
reference or read again in each of four places, and the player as a pointer or a reference. None beat 96.9%. The slot
goes into r11 only in forms that look the player up through `mScene` again, and those differ in other places.
