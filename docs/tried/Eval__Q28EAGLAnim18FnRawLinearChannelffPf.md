# FnRawLinearChannel::Eval

GV4E69-rev0, 0x803631D0, 0x204 bytes, in the linkonce pool. It plays a track of plain numbers: the values of the frame at the time, or a blend of two frames. 129 instructions of 129, 86.8% alike. r5 and r6 change places: the target has the frame in one and the channel count and the blend test in the other, ours has them the other way round. Everything else is the same.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| The committed form | 86.8% | Only the two registers differ. |
| channels, samples, i and nextFrame at the top of the function, or of the last arm, in every combination | 86.8% or lower | The two registers don't change. |
| Early returns for the two ends, the blend test in a bool or the other way round, mNumFrames - 2 as the limit | 86.8% or lower | The same. |
| The address as &GetFrames()[...], the factors swapped, a copy of the frame | 86.8% or lower | The same. |

About 70 forms were compiled. GCC gives out these two registers by how often and how long each value is used, so EA's function reads one of them once more or once less.
