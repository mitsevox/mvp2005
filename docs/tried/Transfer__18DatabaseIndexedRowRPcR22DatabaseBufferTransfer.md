# Transfer__18DatabaseIndexedRowRPcR22DatabaseBufferTransfer

GV4E69-rev0, 0x8053B720, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Transfer each tail word and alternating pair blocks through the original cursor. Both emit 65 instructions. ProDG assigns different saved registers to the cursor and loop counters. | 99% |
| Reuse one traversal index across the tail-word and pair loops. The loop bounds and transfers stay the same, and ProDG assigns the saved registers as in the native body. | 100% |

The linked build retains the retail body.
