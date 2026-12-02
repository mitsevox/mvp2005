# GetAttribute

GV4E69-rev0, 0x803D2D74, 0x88 bytes. The block is a sorted variable-length table with an unsigned halfword key and one pointer per entry.

The retained form uses a private inline binary search which returns the matching entry or null. The caller's pointer changes only when the search finds a key. The trial scores 48.5% by instruction sequence and 50.0% in the full report. The compiler skips the retail stack copy of the key and arranges the binary search and null check differently. The original object remains NonMatching.
