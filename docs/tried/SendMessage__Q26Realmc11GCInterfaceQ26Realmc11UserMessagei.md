# GCInterface::SendMessage (GV4E69-rev0, 0x803EF05C)

| Form | Measured result |
| --- | --- |
| Switch over the two user messages and assign the normalized argument directly to a bool | 40/37 instructions, 80.52% sequence agreement. The case layout and normalization each differ. |
| Check cancel-wait first and handle the flag in an else-if | 39/37 instructions, 78.95% sequence agreement. Both the cancel path and the flag store branch differently. |
| Handle the optional flag outside the cancel-wait case | 39/37 instructions, 84.21% sequence agreement in trial. The retained build scores 91.35135% in objdiff. The control-flow blocks align, with a compare/branch sequence for the normalized flag where the target uses carry arithmetic. |
| Use an unsigned comparison to normalize the signed argument | 39/37 instructions, 84.21% sequence agreement. The same compare/branch sequence remains. |

The retained form uses the existing mutex interface. Its flag assignment preserves the zero/nonzero behavior for positive and negative arguments. The unit stays NonMatching.
