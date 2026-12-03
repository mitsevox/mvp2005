# cBallState::FindPreviousEvent (0x80193828)

The first direct reverse indexed scan measured **76.95% in the combined objdiff**. It starts
with the last occupied slot and returns its address only on ordered greater-than of
query time over the stored timestamp. Equal and unordered comparisons continue the scan.

Using the state entry table directly and binding the current entry gives
**99.55%** with the target's loop bound and byte offset. The only remaining
difference is the operand order of the index and base addition. The signed
reverse index expresses the empty-table case without a pointer before the first
element.

Indexing the table directly for both the comparison and pointer return gives
the target's operand order and matches all 22 instructions.
