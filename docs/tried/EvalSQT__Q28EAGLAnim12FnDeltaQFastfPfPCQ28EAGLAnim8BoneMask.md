# FnDeltaQFast::EvalSQT

GV4E69-rev0, 0x803BFDD4, 0xA84 bytes. It plays a track of rotations stored as steps of 2 and 4 bytes: it unpacks the key before the time and the next one, keeps both for the next call, and blends them. 673 instructions of 673, 99.7% alike. The test that decides whether to start again from the bin's first key goes to cr7 in the target (cmpw cr7 and bge cr7) and to cr0 in ours.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| restart = key < mKey && !lbl_80627280 (committed) | 99.7% | Only the condition register differs. |
| The two tests in nested ifs, with ?:, with & or &=, with the operands swapped, with key - mKey < 0, in an int, in two variables, set to true first, and in an inline function | 99.7% or lower | cr0, or more instructions. |
| GetBinMask as (1 << shift) - 1 with a signed 1 | 672 instructions, 91.3% | |
| GetBinMask returning an int | 673 instructions, 99.7% | The same code. |
| GetBinMask returning an int, with a signed constant | 673 instructions, 99.6% | |

About 70 forms of the test were compiled. GCC uses cr7 for a comparison whose result was needed as a value when the registers were given out and no longer was afterwards. FnDeltaQ::EvalSQT (0x803C3F80, not written yet) has the same test.
