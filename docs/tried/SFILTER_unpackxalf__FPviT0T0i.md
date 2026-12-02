# SFILTER_unpackxalf (GV4E69-rev0)

The XA loop filter feeds either the next part of the original sample or a separate loop buffer. It restores the predictor and skips the leading frames when replaying from a block that starts before the loop point.

| Form | Measurement |
| --- | --- |
| Copy predictor state directly to and from the filter state | 91.15% objdiff, 153 instructions. The generated code does not materialize the retail stack copy on either path. |
| Use a decoder-state snapshot for the predictor copy and restore | 97.65% objdiff, 162 instructions. The code reaches the target instruction count. The stack frame and register choices around block selection and decode differ. |

The second form keeps the predictor snapshot local while the decoder updates the live stream.
