# AppendDatabaseIndexedRowSequenceWord

GV4E69-rev0, 0x8053CB1C, pinned ProDG profile for `unk_8052A208.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Search the five original byte slots and extend the active count through the sequence subobject. Both emit 30 instructions. The compiled loop hoists the sequence base instead of forming it after loading the index pointer. | 91.333336% |

Flattening the sequence fields produces 81.36% instruction-only agreement. Using the pointer through the local sequence reference in every access produces 70% and saves an extra register. Keeping the typed group with the row-relative index pointer reaches 93.33% instruction-only agreement.

The typed source remains for comparison. The linked build retains the retail body.
