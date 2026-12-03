# Snd::Util::ReallocBuf

For `GV4E69-rev0`, the routine grows the element capacity, allocates the
replacement buffer, and copies and releases the previous allocation.

| Form | Measurement |
| --- | --- |
| Keep the previous capacity and grow a local capacity in a while loop | 94.324326% in the full objdiff report. The 37 instructions retain the same allocation and copy sizes. ProDG moves the initial capacity copy ahead of the inner compare and its branch reaches the store. Retail branches around that store. |
| Express the same growth with a for loop or double the capacity by adding it to itself | The 37-instruction trial keeps the same compare and branch differences. |
| Use an unconditional first doubling inside a do-while loop | 84.93% in the native instruction trial, with 36 instructions. It loses the inner guard present in retail. |

The source keeps the local growth loop. The original object remains linked.
