# FindDatabaseIndexedRowByteIndex

GV4E69-rev0, 0x8053B210, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Use the low unsigned byte of the row's player count. ProDG emits a byte load and reverses the index operands. The native loop loads the word and masks its low byte. | 83.888885% |

The typed source remains for comparison. The linked build retains the retail body.
