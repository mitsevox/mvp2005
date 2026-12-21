# CPU pitch scores for swing timing (0x801D6A1C)

Using the canonical player lookup, the pitch history query and the weighted rating calculations
scores 86.353935% on GV4E69-rev0. The fixed pitcher slot lookup compiles inline, while retail
calls the same lookup out of line. The absolute value calculations also skip the retail
intermediate stores and subsequent reloads.

Exact (100% objdiff) with `abs(float)` assigned back to the target components and the out-of-line `GetPlayer(ePlayerSlot)`.
