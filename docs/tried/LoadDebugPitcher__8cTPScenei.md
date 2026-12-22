# cTPScene::LoadDebugPitcher (0x801A57C8)

Puts the programmer's own pitcher on the mound of a debug scenario. **Committed: 83.16883% (objdiff),
50.7% by `trial.py`**, 73 instructions of 77. The calls, their order and the strings are the
target's. What differs is how the pitcher and the stamina reach the code after the two reads.

| Form | trial.py |
| --- | --- |
| As committed: one inline that clears both, called for either side | 50.7%, 73 of 77 |
| An unused array of three in place of `playerID` | 72.3%, 78 of 77 |
| The same array, two long | 57.3%, 73 of 77 |
| One call with the setting's name chosen by `?:`, the stamina cleared apart | 64.7% |
| The number read with `atoi` out of a text, with a loop or `do` around it | 64.7% to 70.6% |
| Two separate tests of the side | 67.9% |
| The roster test moved to an inline of the team | 54% to 66% |

The array comes closest because it moves the stack slots, but only its first word is ever used, so
it is not a form anyone would write. In the target the stamina is cleared once, after both branches
have met, and the frame is 8 bytes smaller than with the array.
