# cJumbotronPicture::Release

`GV4E69-rev0`, 0x802B2EF0, unit `assetmanager_all`, the unit's flags.

The source in `assetmanager.cpp` gives 29 instructions of 29, 72.4% in `tools/match/trial.py`. The instructions are the
target's; only two registers are exchanged. The target has the object in r30 and the place in the list in r31.

| Source form | Instructions | Trial similarity |
| --- | ---: | ---: |
| Delete the picture, then `SetPicture(i, 0)`; `if`, delete and clear for the title (kept) | 29 | 72.4% |
| `mPictures[i] = 0` in place of `SetPicture` | 29 | 72.4% |
| An `if` before the delete of the picture, or the picture in a local | 29 | 72.4% |
| `int i` declared outside, or a `while` loop | 29 | 72.4% |
| The title in a local, an early return without one, or an inline that takes a reference to it | 29 | 72.4% |
| The loop counts down, or `unsigned int i` | 29 | 58.6% |
| A pointer or a reference to the picture | 28 | 52.6% |
| `short i` | 30 | 33.9% |
| A `do` loop | 29 | 37.9% |
| The title cleared after the `if` | 29 | 96.6% |

The last form gives the target's registers, but it clears the title when there is none, where the target jumps over the
store (0x802B2F40).
