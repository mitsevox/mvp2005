# VP6_CreatePBInstance

Retail GV4E69-rev0, 0x80395C68, using the pinned VP6 ProDG 3.9.3 `-O2` profile.

The retained nested allocation and setup checks emit 75 instructions against 75, with 94.67% normalized instruction similarity and 97.24% in objdiff. The block-size initialization, the first null result, and a CR1 clear before zeroing the heap object still differ. A separate early return with chained block defaults reached 94.04% in the normalized comparison and emitted 76 instructions. The direct typed aggregate copy and grouped allocation cleanup remain in the unit.
