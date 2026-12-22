# FnDeltaQuatChan::EvalSQT

GV4E69-rev0, 0x803CBFD8, 0x1A8 bytes. It plays a packed track of rotations into a pose. 105 instructions of 106, 73.9% alike. The target makes one more copy of the frame number before the clamp, which moves the registers behind it.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The form of FnDeltaQuatChan::Eval, which is exact, with the pose's address (committed) | 105 instructions, 73.9% | One copy is missing. |
| nextFrame declared before wholeFrames, or as wholeFrames + 1 | 105 instructions, 73.9% | The same code. |
| wholeFrames given to DecompressFrame or DecompressValuesIndexed | 105 instructions, 73.9% | The same code. |
| No wholeFrames, or no nextFrame | 104 instructions, 57.1% | |
