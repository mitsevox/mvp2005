# TrackLivePlayActors at 0x801B7394

**In the source: a labelled fake match, identical.** The player is read through `GetPlayerEntry`, an inline
that only returns `players[slot]` by reference. EA's own form is still wanted.

In the plain forms only register choices differ. The target keeps the scene in r11 and the watched slot in r10 at the
top of the function, and the slot in r10 again where it steps back; they use r10 and r11.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Slot passed to `GetPlayer(int)`, `++` and `--` of the slot | 524 / 524 | 97.3% |
| Slot in an `int` local first | 524 / 524 | 97.3% |
| Scene in a local first | 524 / 524 | 97.3% |
| Slot passed as an `ePlayerSlot` | 520 / 524 | 89.7% |
| Read straight from `mPlayers` | 520 / 524 | 89.7% |
| Slot stepped with `+ 1` and no limit | 519 / 524 | 88.2% |

The target adds the slot to the address of the players as two plain numbers. The compiler does that when
the entry or the address comes out of an inline function: also identical are the players in a small object
returned by value whose `Get` returns a reference (without the reference 99.8%), and the address put through
an `int`. The inline that takes the scene instead of its players gives 97.3%, and so does one that returns
the players. Inside `GetPlayer(int)` the small object breaks eight other functions of the file. 135 forms
with plain getters and pointers gave no more than 97.3%, and neither did 2,880 random rewrites and 20 forms
with references, copies and empty loops.
