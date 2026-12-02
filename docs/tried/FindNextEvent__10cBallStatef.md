# cBallState::FindNextEvent (0x80193750)

The direct indexed forward search measures **83.72% in the combined objdiff**. Target
0x80193790 ORs the comparison's equal and less-than bits, so the source selects an
entry only when query time is ordered less-than or equal to its timestamp. An early
trial with negated greater-than had the same objdiff score and treated unordered
input differently.

GCC advances a data pointer for the indexed loop. The target keeps a separate byte
index and retains the original array base for the address it returns. The loop and
result registers differ even though the array and timestamp tests agree.
