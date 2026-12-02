# RCMP::AUDIO_PLAYER::SetSpeed

Target `GV4E69-rev0` at `0x8038E694`. It reports zero before a stream is available. For an open
stream it updates the pitch under the SND critical section and returns the pitch operation's status.

| Source form | Measured objdiff |
| --- | --- |
| Early zero return with the critical section below it | 82.2% |
| Early zero return with an explicit else arm | 82.2% |
| Assign the result in each arm and return it after the branch | 98.0% (retained) |

The remaining differences are the swapped allocation of the receiver and speed argument to
`r30` and `r31`, and a shared result register for the invalid-handle path.
