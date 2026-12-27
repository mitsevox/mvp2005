# cTPScene::LoadDebugPitcher (0x801A57C8)

Puts the programmer's own pitcher on the mound of a debug scenario. **In the source: a labelled fake
match, identical.** `memset(&playerID, 0, sizeof(playerID));` in the loop that never runs. Without it
67.1% by `trial.py`, 75 instructions of 77: the target keeps the pitcher's number on the stack, and that
form in a register.

The text `debug_pitcher_%s_%d` (0x805CE884) stands with the function's own texts, and no instruction
reads it. A loop that the count 0 keeps from running makes it. What the loop did with each name is
not known. With any call in it that takes the address of the pitcher's number the function is
identical, a call of a function that is only declared among them. Which one EA's code had is not known;
`memset` claims the least. `sscanf` is not it: no format of its own is among the texts.

| Form | trial.py |
| --- | --- |
| Two `?:` for the sides, `playerID = ReadDebugNumber(name)` in the loop | 67.1%, 75 of 77 |
| The same, with an empty loop body or `playerID = 0` in it | 67.1%, 75 of 77 |
| One `if` and `else` for both numbers, with the call of the declared function in the loop | 86.5%, 78 of 77 |
| One inline that clears both numbers through pointers, called for each side | 50.7%, 73 of 77 |
