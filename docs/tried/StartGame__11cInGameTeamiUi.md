# cInGameTeam::StartGame

GV4E69-rev0, 0x80096EE8, pinned ProDG profile for `database_all.cpp`.

One difference: where the starting pitcher's line is cleared, retail stores the player ID with the
address step in one instruction (`stwu r11,0x238(r9)`) and then the bytes at +7, +4, +5 and +6. ProDG
steps the address first and stores the byte at +7 before the ID. ChangePitcher clears a line through
the same inline and is exact. Scores are instruction likeness; retail has 152 instructions.

| Form | Result |
| --- | --- |
| `AddPitcherUsed(pitcher, 0, 0)` (committed) | 93.8%, 153 instructions |
| `int` parameters for the inning, the runners or both | 93.8%, 153 instructions |
| The index in a local first | 93.8%, 153 instructions |
| `Reset` clears the player ID last | 93.1%, 153 instructions; ChangePitcher falls to 88.7% |
| The runners stored before the inning | 92.5%, 153 instructions; ChangePitcher falls to 97.9% |
| The player ID stored last | 86.6%, 153 instructions; ChangePitcher falls to 96.9% |
| Written out in StartGame without the two zero stores | 86.5%, 144 instructions |
| A reference to the line | 84.5%, 144 instructions; ChangePitcher falls to 72.8% |
| `tired` as one expression, or set by one `if` with both tests | 91.4%, 152 instructions |
| The batting order loop on `GetCount()` | 89.3%, 155 instructions |
