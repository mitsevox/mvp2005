# Set all pitch aim zone bounds

GV4E69-rev0 `0x80237154`. The method saves the owner, sets up nine rectangles from the signed
inner and outer extents, then configures the two zero-bounds fallbacks and clears their
preferences to -1. The target calls the entry setter eleven times, with indexes
0, 7, 1, 5, 3, 4, 2, 6, 8, 9, 10 in that order.

The submitted form expresses each call using the same corner construction as the entry setter.
It gives 330 of 339 target instructions and 65.96755% in objdiff. ProDG uses a different
argument-copy schedule and keeps a different set of the signed components in registers.

Exact (100% objdiff) with two named corners for each entry, the opposite one built first.
