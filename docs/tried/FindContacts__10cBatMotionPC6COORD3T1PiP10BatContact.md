# cBatMotion::FindContacts (0x80197C0C)

98 instructions of 98, 65.3% alike, 82.30% in objdiff. The calls, the copies and the results
agree. The order in which the loop copies the two points and the zero vector does not, and the
saved registers for their addresses follow from it.

- The points read by index: 98, 61.2%.
- The pointers moved on as the points are read: 98, 62.2%.
- The contacts written by the count instead of through a moving pointer: 102, 42.0%.
- The place of a contact stored before its time: 98, 66.3%, and 67.4% with `end` declared before
  `start`. The loop's first half stays in another order.
- The two points, the zero vectors and the share declared in every order, with an empty
  `do { } while (0)` or emptied checks between them: at most 67.4%. 9,120 random rewrites reached
  71.4%, with `start` declared outside the loop and set after an emptied check that reads `to`.
