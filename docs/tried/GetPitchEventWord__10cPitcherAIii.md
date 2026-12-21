# Pitch event data lookup

GV4E69-rev0 at `0x80235E84`. Construct a temporary pitch entry, look up the selected pitch
for the specified team, and return its +0x18 word. The direct local object scores
74.454544% in the pinned objdiff report. The comparison has 21 instructions against
22 because GCC rematerializes the stack address and uses a different callee-save frame.

Exact (100% objdiff) with the entry's constructor calling an inline `Reset` that is defined after the class.
