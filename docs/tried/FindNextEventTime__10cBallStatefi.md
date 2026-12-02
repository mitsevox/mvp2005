# cBallState::FindNextEventTime (0x801937B4)

The first direct indexed forward search with a kind filter measured **83.62% in the combined
objdiff**. Target 0x801937B4 checks time before kind, gives equal and unordered times the
same path as future times, and uses -1 as the no-result sentinel. The source preserves
that test order and the sentinel.

Using the state entry table directly, binding the current entry and keeping the
time and kind comparisons together gives **92.76%** with the expected separate
byte index and base. The remaining differences are the order of the first two
loads and stores, and the operands of the addition that forms the entry pointer.
