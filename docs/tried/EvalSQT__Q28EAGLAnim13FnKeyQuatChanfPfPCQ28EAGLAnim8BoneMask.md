# FnKeyQuatChan::EvalSQT

GV4E69-rev0, 0x803CCB50, 0x488 bytes. It plays a track of rotations that has keys at uneven times: it finds the two keys around the time, unpacks both and blends each bone. 289 instructions of 290, 88.1% alike. The target copies the key count once more (mr r4,r29) before the search.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The form of FnKeyLerpChan::EvalSQT, which is exact, with the blend of FnKeyQuatChan::EvalSQTMask (committed) | 289 instructions, 88.1% | The copy is missing. |
| map->mNumFrames in place of numKeys | 290 instructions, 89.3% | The count is right by accident: the target has the copy, ours loads the member again after the search. |
| numKeys as an unsigned short or an unsigned int | 289 instructions, 88.1% | The same code. |
| The locals in 17 other orders, before and after the search | 289 to 293 instructions, 72.7% to 89.5% | No form copies the count before the search and keeps the rest. |
| i and channel declared in each loop | 288 instructions, 82.0% | |
| The blended bone's address without a pointer of its own | 293 instructions, 70.3% | |
