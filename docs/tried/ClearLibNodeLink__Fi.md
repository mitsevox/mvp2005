# ClearLibNodeLink (GV4E69-rev0)

Retail 0x803787E4 clears a reusable link slot. All forms set the reciprocal, next
and previous indices to -1, clear the node pointer and mark the slot free.

| Form | Instruction agreement | Instructions |
| --- | ---: | ---: |
| Individual indexed stores, next before previous | 50.0% | 16 / 16 |
| Chained assignment to the two neighbor indices | 43.8% | 16 / 16 |
| Individual stores through a reference to the slot | 20.7% | 13 / 16 |
| Individual indexed stores, previous before next | 43.8% | 16 / 16 |

The first form measures 87.6875% in objdiff. It uses the same field offsets and
values as retail, but the compiler schedules the neighbor stores differently. The
retail body remains linked.
