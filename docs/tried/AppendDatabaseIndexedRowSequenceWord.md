# AppendDatabaseIndexedRowSequenceWord

GV4E69-rev0, 0x8053CB1C, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Search the five places of the rotation (`mRotation`) and add to its count. Both emit 30 instructions. The compiled loop works out the address of the rotation before the loop instead of after loading the index pointer. | 91.333336% |

Separate count and place fields in the row instead of the list class produce 81.36% instruction-only agreement. Using the pointer through a local reference to the rotation in every access produces 70% and saves an extra register. Keeping the list with the row-relative index pointer reaches 93.33% instruction-only agreement.

The typed source remains for comparison. The linked build retains the retail body.
