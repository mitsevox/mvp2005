# cBallState::FindPreviousEventTime (0x80193880)

The direct reverse indexed scan with the kind filter measures **83.04% in the combined
objdiff**. 0x801938C0 skips the entry on ordered less-than or equal before testing
kind. It can therefore select an entry on unordered input, unlike the unfiltered
reverse lookup. A trial with a strict greater-than selection had the same objdiff
score. The source preserves the target's skip condition and -1 sentinel.

Target code walks through a separate byte offset, while the source compiles to pointer
induction with different register allocation and loop branches. The signed index also
expresses the empty-table case without forming a pointer before the first entry.
