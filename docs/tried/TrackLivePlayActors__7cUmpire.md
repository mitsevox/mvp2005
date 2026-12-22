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

`ai_all.cpp` remains `NonMatching` and links the original code.
