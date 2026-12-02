# CPU pitch adjustment score

GV4E69-rev0 at `0x80239F58`. Use the normal pitching interpolation helper for the three
factors and subtract the signed offset selected by the base score index. The index uses the
retail ceil call and rounds its result to float before conversion. This form scores
61.644627% in pinned objdiff. The target retains more stack copies of the interpolation
inputs and results before the ceil call.
