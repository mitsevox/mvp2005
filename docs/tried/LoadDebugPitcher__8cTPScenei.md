# cTPScene::LoadDebugPitcher (0x801A57C8)

Puts the programmer's own pitcher on the mound of a debug scenario. **Committed: 85.2% by
`trial.py`**, 78 instructions of 77. The calls, their order and the strings are the target's. What
differs is the read of the pitcher and the stamina: the target handles the home side first and clears
the stamina once, after both branches have met; ours handles the away side first, which is the order
of the two texts, and clears the stamina in each branch.

The text `debug_pitcher_%s_%d` (0x805CE884) stands with the function's own texts, and no instruction
reads it. A loop that the count 0 keeps from running makes it. Its call takes the address of the
pitcher, which keeps the pitcher on the stack as in the target.

| Form | trial.py |
| --- | --- |
| As committed | 85.2%, 78 of 77 |
| The home side first | 86.5%, 78 of 77, but the two texts change places |
| No loop | 50.7%, 73 of 77 |
| The loop without the pitcher's address | 50.7%, 73 of 77 |
| One inline that clears one number, called for each side, the stamina after | 64.7%, 59 of 77 |
| The inline clears the stamina before the pitcher | 73.3%, 73 of 77 |
| The pitcher returned, the stamina cleared through a pointer | 73.3%, 73 of 77 |
| One call with the setting's name chosen by `?:` | 32.7%, 27 of 77 |
| A `for`, `while` or `do` between the two stores of the inline | 65.4% to 69.2%, 79 of 77 |
| The roster test moved to an inline of the team (without the loop) | 54% to 66% |
