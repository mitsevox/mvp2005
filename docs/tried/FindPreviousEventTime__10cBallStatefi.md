# cBallState::FindPreviousEventTime (0x80193880)

The first direct reverse indexed scan with the kind filter measured **83.04% in the combined
objdiff**. 0x801938C0 skips the entry on ordered less-than or equal before testing
kind. It can therefore select an entry on unordered input, unlike the unfiltered
reverse lookup. A trial with a strict greater-than selection had the same objdiff
score. The source preserves the target's skip condition and -1 sentinel.

Using the state entry table directly, binding the current entry and testing
time then kind in one expression gives **92.50%** with the target's byte offset
and separate array base. The remaining differences are the order of the first
two loads and stores, and the addition operands for the entry pointer. The signed
index expresses the empty-table case without a pointer before the first entry.
