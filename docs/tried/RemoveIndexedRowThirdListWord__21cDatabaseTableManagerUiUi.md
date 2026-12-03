# cDatabaseTableManager::RemoveIndexedRowThirdListWord (0x8007EC94)

The typed row lookup and unsigned shift retain the first-match removal and the third list's packed byte storage. The shift reads through the old active count before the count is decremented. The row constructor at `0x8053BCD8`–`0x8053BCEC` places the two-byte third-list range at row `+0xE8`; the following byte at `+0xEA` remains within the row's packed storage.

Using the existing `GetRow` inline measures **99.78261%** in the stock `GV4E69-rev0` report. Comparing the instructions and relocations leaves one difference at `0x8007ECC8`, where the candidate exchanges the two operands of the indexed row-address `add`. Explicit typed indexing through the store, using a reference to the selected row, and using a local array base produce the same 45 of 46 instructions with the same external calls. The configured unit continues to link the original body.
