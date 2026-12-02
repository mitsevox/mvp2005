# cBallState::FindPreviousEvent (0x80193828)

The direct reverse indexed scan measures **76.95% in the combined objdiff**. It starts
with the last occupied slot and returns its address only on ordered greater-than of
query time over the stored timestamp. Equal and unordered comparisons continue the scan.

The compiler's pointer induction and branch layout differ from the target's separate
loop bound and byte offset. The source keeps the signed reverse index so the empty
table never forms a pointer before the first element.
