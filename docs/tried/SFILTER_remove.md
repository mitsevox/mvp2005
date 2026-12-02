# SFILTER_remove

The target replaces the head directly when it is the removed item. For an
interior item it finds the predecessor, updates any successor's backward
link and then writes the predecessor's forward link.

The direct traversal scores 71.29% in objdiff. Trials that tested for the
successor in the loop body, walked with a for loop, or included an early null
return reached at most 72.41% in instruction alignment. The compiler still
rotates or merges the search tests differently from the retail loop.
