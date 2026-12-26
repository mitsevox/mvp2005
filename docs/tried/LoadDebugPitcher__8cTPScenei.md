# cTPScene::LoadDebugPitcher (0x801A57C8)

Puts the programmer's own pitcher on the mound of a debug scenario. **Committed: 67.1% by
`trial.py`**, 75 instructions of 77. The calls, their order and the strings are the target's. What
differs: the target keeps the pitcher's number on the stack, and ours in a register.

The text `debug_pitcher_%s_%d` (0x805CE884) stands with the function's own texts, and no instruction
reads it. A loop that the count 0 keeps from running makes it. What the loop did with each name is
not known. With any call in it that takes the address of the pitcher's number the function is
identical, a call of a function that is only declared among them. No such function is known, so that
form is not committed (#351, #463, #503). `sscanf` is not it: no format of its own is among the texts.

| Form | trial.py |
| --- | --- |
| As committed: two `?:` for the sides, `playerID = ReadDebugNumber(name)` in the loop | 67.1%, 75 of 77 |
| The same, with an empty loop body or `playerID = 0` in it | 67.1%, 75 of 77 |
| One `if` and `else` for both numbers, with the call of the declared function in the loop | 86.5%, 78 of 77 |
| One inline that clears both numbers through pointers, called for each side | 50.7%, 73 of 77 |
