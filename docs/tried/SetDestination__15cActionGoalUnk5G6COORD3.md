# Action kind 5 destination

The GameCube rev0 function at 0x80299F0C copies three words from the fielding caller's coordinate into local stack storage and then into goal +0x10, +0x14 and +0x18. It sets the goal's +0x28 word to 1. The local copy preserves all three words and has no observable side effect. The caller at 0x8020EF00 supplies a copy on its own stack and ignores the returned register. The source keeps a by-value COORD3 and assigns it to the goal.

Fixed animation_all profile instruction comparisons against GV4E69-rev0 using the comparator in tools/match/trial.py:

| Source form | Instruction similarity |
| --- | ---: |
| By-value COORD3, direct assignment | 13.33% |
| By-value COORD3, named local copy then assignment | 27.03% |
| By-value COORD3, individual component stores | 6.90% |
| Const reference, direct assignment | 13.33% |
| Const reference, named local copy then assignment | 27.03% |
| Const reference, individual component stores | 6.90% |
| Fluent variants, direct assignment | 19.35% |
| Fluent variants, named local copy then assignment | 36.84% |
| Fluent variants, individual component stores | 13.33% |

The by-value assignment emits one three-word copy. A named duplicate and a fluent return do not reproduce the target. The callers inspected ignore the return. The original source form that emitted both copies remains unresolved.

The retained by-value assignment measures 46.1% in the GV4E69-rev0 objdiff report.
