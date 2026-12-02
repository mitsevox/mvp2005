# cBallFlightUnkRecord constructor (0x80191AD8)

The source switch measures **69.92% in the combined objdiff**. It groups kinds 1 and 2
in the same case and leaves other kinds with the already-stored kind alone. Kind 3 writes
the initial vector and scalar values visible at 0x80191B08 and onward.

The source switch emits 0x90 bytes against the target's 0x98. The case branch order and
the registers addressing the two vector copies and the data subobject differ. Keep the
direct member initializations until the original case and member layout are better known.
