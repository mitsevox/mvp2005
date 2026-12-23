# RCMP::AUDIO_PLAYER::StartSound

Target `GV4E69-rev0` at `0x8038E6F0`. A valid audio request is held until the start operation
clears its hold under the SND critical section.

| Source form | Measured objdiff |
| --- | --- |
| Early zero return with the critical section below it | 81.4% |
| Early zero return with an explicit else arm | 81.4% |
| Assign the result in each arm and return it after the branch | 86.3% (retained) |

The retained form matches the branch direction. The target uses `r30` and a multiple-register
save/restore, while the trial uses `r31` and saves that one register.
