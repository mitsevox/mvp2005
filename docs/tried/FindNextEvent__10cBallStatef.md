# cBallState::FindNextEvent (0x80193750)

The first direct indexed forward search measured **83.72% in the combined objdiff**. Target
0x80193790 ORs the comparison's equal and less-than bits, so the source selects an
entry only when query time is ordered less-than or equal to its timestamp. An early
trial with negated greater-than had the same objdiff score and treated unordered
input differently.

With a local array base GCC advanced a data pointer for the indexed loop. Using
the state entry table directly and binding the current entry produces **99.60%**
with the target's index and base registers. The only remaining difference is
the operand order of the instruction that adds the index and base.

Indexing the table directly for both the comparison and pointer return gives
the target's operand order and matches all 25 instructions.
