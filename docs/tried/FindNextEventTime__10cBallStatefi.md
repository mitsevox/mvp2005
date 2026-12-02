# cBallState::FindNextEventTime (0x801937B4)

The direct indexed forward search with a kind filter measures **83.62% in the combined
objdiff**. Target 0x801937B4 checks time before kind, gives equal and unordered times the
same path as future times, and uses -1 as the no-result sentinel. The source preserves
that test order and the sentinel.

The indexed source loop becomes a walking pointer while the target uses a byte index
and an explicit base, changing the address calculations and the register choices.
