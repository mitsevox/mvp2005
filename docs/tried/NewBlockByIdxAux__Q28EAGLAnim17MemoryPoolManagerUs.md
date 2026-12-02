# NewBlockByIdxAux

GV4E69-rev0, 0x803BDEF4, 0x60 bytes. The target pops a block from the free list for its animation kind. When the list is empty, the pool carves a block using the kind's halfword size before returning it.

| Form | Instruction trial | Finding |
| --- | --- | --- |
| Populate an empty head, then pop it at the common return | 36.4% | The compiler shares the final pop across allocation and reuse. Retail has a separate return on each path. Kept at 55.0% in the full report. |
| Return early for a recycled block | 12.2% | The branch direction, register allocation, and cursor store order differ. |
| Return early for a newly carved block | 20.4% | Keeps two returns, but the new-block path schedules stores and assigns registers differently. |

The existing object remains NonMatching.
