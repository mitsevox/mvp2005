# cBackend::Unk8006A1F4 (0x8006A1F4)

GV4E69-rev0, `src/common/database/ingamedata/backend.cpp`. StartGame calls it on the scorekeeper of the
current game (0x8014D2E4). It is not written in the source, only declared.

The target is 8 instructions. It compares the stadium of the conditions with 37 and 38, the stadiums of
the two batting minigames (STADIUM_MIN1DAY and STADIUM_MIN2DAY), and does nothing in either case. It
also makes a frame of 0xA8 bytes that nothing reads or writes. What the two cases did, and what the frame
was for, is not in the executable.

The percentages are from trial.py.

| C++ form | GV4E69-rev0 |
| --- | --- |
| An empty function, or a switch with two empty cases | 1 instruction, 22.2%: the compiler drops the switch. |
| The switch with an unused `char text[160]` before it | 3 instructions, 54.5% |

A form that only fills the frame and keeps the comparisons would be a guess, so none is kept.
