# CreateUmpireSignal at 0x801B9438

The three words of the umpire's position are copied to the stack in another order: the target
stores x, y, z and ours stores x, z, y, with other registers. Everything else agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Position copied to a local after the actions are taken, then the direction (in the source) | 122 / 122 | 95.1% |
| Position copied from an inline that returns a reference | 122 / 122 | 95.1% |
| Position copied from an inline that returns a copy | 121 / 122 | 92.2% |
| No local for the direction | 114 / 122 | 82.2% |
| Direction worked out after the goal is started | 123 / 122 | 76.7% |
| Position copied before the actions are taken | 122 / 122 | 72.1% |
| Position as a reference | 115 / 122 | 71.7% |
| No local for the position | 115 / 122 | 71.7% |

270 more forms of the position, the direction and the goal, each through several inline helpers, and
5,760 random rewrites gave no more than 95.1%.

`ai_all.cpp` remains `NonMatching` and links the original code.
