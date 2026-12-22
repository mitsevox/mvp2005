# FnPoseAnim::EvalPose

GV4E69-rev0, 0x803D4B60, 0x52C bytes. It blends two poses of a palette: it finds the keys around the time, then blends the positions and rotations of the bones. 329 instructions of 331, 60.9% alike. The target keeps a second copy of the key and of a frame number, multiplies the pose index in another order, and copies the count again before the rotation loop.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The committed form | 329 instructions, 60.9% | Two copies are missing. |
| The search in an inline function that takes the map, the player or the frame numbers | 60.9% or lower | No form has both copies. |
| The search with a variable of its own | 330 instructions, 59.9% | One copy more, in another place. |
| The frame numbers and the frame count from the members or from locals at the top | 60.9% or lower | The same. |
| The next pose's index, the first index or both read where they are used; the factors swapped | 60.9% or lower | The product keeps its order. |
| The rotations in a while loop | 328 instructions, 60.7% | |
