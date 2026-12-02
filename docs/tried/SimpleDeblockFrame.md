# SimpleDeblockFrame

Retail GV4E69-rev0, 0x80397054, using the pinned VP6 ProDG 3.9.3 `-O2` profile.

The retained plane switch and row copying loops emitted 132 instructions against 135, with 69.66% normalized similarity and 87.92593% in objdiff. The initial row receives horizontal filtering only. The remaining rows receive vertical filtering and then alternating horizontal and vertical edge callbacks. Register assignment in the inner loops and the scheduling of plane offsets remain unresolved.
