# GetOrInsertRow__23DatabaseIndexedRowStoreUi

GV4E69-rev0, 0x8053C40C, pinned ProDG profile for `tourneylogic_all.cpp`.

| Form | Full objdiff result |
| --- | --- |
| Assign the result in the existing-key and insert branches. The pinned compiler emits all 41 instructions with a different result load and register assignment on the existing-key path. | 89.12195% |

Returning directly in both cases produces 58.54% instruction-only agreement. The pinned compiler reverses the branch and moves the existing-key path below the insertion.

The typed source remains for comparison. The linked build retains the retail body.
