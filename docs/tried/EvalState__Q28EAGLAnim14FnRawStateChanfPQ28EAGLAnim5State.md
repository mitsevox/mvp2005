# FnRawStateChan::EvalState

GV4E69-rev0, 0x803BE2E0, 0x1E0 bytes. It finds the key at or before a time, from the key found last, and unpacks it. The backward loop compares the time with the key's address read as a float (stw and lfs at stack +8), so it practically always stops at its first key.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| `*(float*)channel->GetKey(i)` for the time and `channel->GetKey(i) + sizeof(float)` for the state, through two inline members, at every use | 129 instructions of 120 | The key's address isn't kept from the test to the Decode call. |
| The key in a variable, GetKeys with both ends written out | 118 to 120 | Each arm of GetKeys adds up its own address inside the loops. The target adds once before the loop. |
| The end of the fields from its own function (GetFieldsEnd) | 119 | The address moves out of both loops. |
| key = GetKeys(), then key += offset (committed) | 120 instructions, 90.8% | In the backward loop the key size is still used from the first register instead of a copy, and the two start addresses change places. |
| The float read in an inline function of its own | 119, 120 | No closer. |
