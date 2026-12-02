# Reset__13cGoalMovement (0x8028F34C)

Retail initializes the embedded request's starting selection, sentinels and zero vectors. A first
individual-bitfield trial used an unsigned mode byte, selecting immediate +255 and the wrong
clear span for the first flags assignment. The submitted form includes all bits cleared by retail
and preserves the byte value written as the mode sentinel. It uses 62 instructions versus 61.
Independent loads and stores are scheduled differently and the two-bit field clears use `rlwimi`
instead of retail masks.

The submitted source measures 81.77049% in GV4E69-rev0 objdiff and remains in the
NonMatching `animation_all` object.
