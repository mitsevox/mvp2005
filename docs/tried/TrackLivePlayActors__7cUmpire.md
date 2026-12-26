# TrackLivePlayActors at 0x801B7394

Only register choices differ. The target keeps the scene in r11 and the watched slot in r10 at the
top of the function, and the slot in r10 again where it steps back; ours uses r10 and r11.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Slot passed to `GetPlayer(int)`, `++` and `--` of the slot (in the source) | 524 / 524 | 97.3% |
| Slot in an `int` local first | 524 / 524 | 97.3% |
| Scene in a local first | 524 / 524 | 97.3% |
| Slot passed as an `ePlayerSlot` | 520 / 524 | 89.7% |
| Read straight from `mPlayers` | 520 / 524 | 89.7% |
| Slot stepped with `+ 1` and no limit | 519 / 524 | 88.2% |

The target adds the slot to the address of the players as two plain numbers. The compiler does that when
the address comes out of a small object returned by value: `slot >= 0 && slot <= 12 ?
mScene->GetPlayers().Get(slot) : 0`, where `Get` returns a reference, is identical. It was not taken (Hostile review of #503): a class with one user that only passes on `mPlayers[slot]`. Inside `GetPlayer(int)` it
breaks eight other functions of the file. 135 forms with plain getters and pointers gave no more than
97.3%, and neither did 2,880 random rewrites.

`ai_all.cpp` remains `NonMatching` and links the original code.
