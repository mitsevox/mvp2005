# cTPScene::LoadDebugPitcher (0x801A57C8)

Puts the programmer's own pitcher on the mound of a debug scenario. **Committed: 50.7% by
`trial.py`**, 73 instructions of 77. The calls, their order and the strings are the target's. What
differs is the read of the pitcher and the stamina: the target keeps the pitcher's number on the
stack, handles the home side first and clears the stamina once, after both branches have met. Ours
keeps the number in a register, handles the away side first, which is the order of the two texts, and
clears the stamina in each branch.

The text `debug_pitcher_%s_%d` (0x805CE884) stands with the function's own texts, and no instruction
reads it. A loop that the count 0 keeps from running makes it. What the loop did with each name is
not known. A clue: when its call hands the address of the pitcher on to a function outside, the
pitcher stays on the stack as in the target. No such function is known, so that form is not committed.

| Form | trial.py |
| --- | --- |
| As committed, `ReadDebugPitcher(name, &playerID, &stamina)` in the loop | 50.7%, 73 of 77 |
| The loop calls a function that is only declared, with the pitcher's address | 85.2%, 78 of 77 |
| The same, the home side first | 86.5%, 78 of 77, but the two texts change places |
| No loop | 50.7%, 73 of 77 |
| One inline that clears one number, called for each side, the stamina after | 64.7%, 59 of 77 |
| The inline clears the stamina before the pitcher | 73.3%, 73 of 77 |
| The pitcher returned, the stamina cleared through a pointer | 73.3%, 73 of 77 |
| One call with the setting's name chosen by `?:` | 32.7%, 27 of 77 |
| A `for`, `while` or `do` between the two stores of the inline | 65.4% to 69.2%, 79 of 77 |
| The roster test moved to an inline of the team (without the loop) | 54% to 66% |
