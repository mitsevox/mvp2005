# FnStatelessQ::EvalSQT

GV4E69-rev0, 0x803D2DFC, 0x5C8 bytes. It plays a track of rotations whose frames are all complete, from halfword samples. 372 instructions of 370, 87.9% alike. Ours clears the upper half of the frame count again before the test for the last frame; the target uses the register as it is.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| channel->mNumFrames at every use (committed) | 372 instructions, 87.9% | One clrlwi too many before numFrames - 1. |
| The count minus one in an int, key > mNumFrames - 2, or an unsigned comparison | 372 instructions, 87.9% | The same code. |
| key + 1 >= mNumFrames | 373 instructions, 82.1% | |
| The count in an int or an unsigned short from the start | 362 instructions, 64.2% | The target loads it again for every test. |
