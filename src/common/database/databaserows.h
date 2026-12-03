#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

// In progress. The table accessors establish the record stride.
struct DatabaseStoredRow {
    char mUnknown00[0x38];  // Fields before the stored flags remain unresolved.
    unsigned int mFlags;    // 0x38. The high bit marks a changed row.
    char mUnknown3C[0x6B0]; // The retained readers own the rest of the 0x6EC-byte row.
};

// In progress. A contiguous row array follows this header.
struct DatabaseStoredRows {
    unsigned int mCount;
    int mSelectedRow;       // 0x04. Negative one denotes no selection.
    char mUnknown08[0x10]; // Unresolved fields before the row array.

    DatabaseStoredRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return reinterpret_cast<DatabaseStoredRow*>(this + 1) + index;
        return 0;
    }
};

#endif
