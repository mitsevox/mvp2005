# cBatMotion::FindContacts (0x80197C0C)

98 instructions of 98, 65.3% alike, 82.30% in objdiff. The calls, the copies and the results
agree. The order in which the loop copies the two points and the zero vector does not, and the
saved registers for their addresses follow from it.

- The points read by index: 98, 61.2%.
- The pointers moved on as the points are read: 98, 62.2%.
- The contacts written by the count instead of through a moving pointer: 102, 42.0%.
