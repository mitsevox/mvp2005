# transferframes

This drains the pending output buffer and updates the two cursors and remaining
frame counts. The direct bounded-copy form scores 84.69% in objdiff and 54.55%
in the instruction alignment trial (38 versus 39 instructions).

Trial variants with a conditional expression or an explicit if for the
count minimum and different source, destination, request and availability
declaration order did not improve the 54.55% trial alignment. The current
compiler assigns the two long-lived state/count registers in the opposite
order and omits one register copy before the call.
