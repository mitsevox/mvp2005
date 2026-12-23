# UpdateDigits at 0x80185E38

The target multiplies the batter's place in the roster by 52 in r0 and ours does it in r9.
Everything else agrees.

| Source form | Trial instructions | Trial similarity |
| --- | ---: | ---: |
| Row of the roster read in the call (in the source) | 563 / 563 | 99.5% |
| Place in the roster in an `int` first | 563 / 563 | 99.5% |
| Place in the roster in an `unsigned char` first | 563 / 563 | 99.5% |
| Player ID in a local | 563 / 563 | 99.5% |
| Player ID from `GetPlayerID(GetCurrentBatterIndex())` | 563 / 563 | 99.5% |
| Team through a pointer | 563 / 563 | 99.5% |
| Row of the roster as a reference | 563 / 563 | 98.8% |
| No local for the team | 566 / 563 | 95.1% |
| Player ID from `GetCurrentBatterID()` | 564 / 563 | 74.9% |

`ai_all.cpp` remains `NonMatching` and links the original code.
