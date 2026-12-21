# CPU pitch adjustment score

GV4E69-rev0 at `0x80239F58`. Use the normal pitching interpolation helper for the three
factors and subtract the signed offset selected by the base score index. The index uses the
retail ceil call and rounds its result to float before conversion. A single product
expression scored 61.644627% in pinned objdiff and associated the wrong pair of factors.
Computing the delivery factor from stamina and pitch value first preserves the target's
multiply and fused adjustment order. The faithful form scores 58.471073% while the target
retains more stack copies of the interpolation inputs and results before the ceil call.

Exact (100% objdiff) with named range ends, the shared `Interpolate` and a `switch` on the clamped index.
