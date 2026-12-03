#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

// In progress. The table accessors establish the record stride.
struct DatabaseStoredRow {
    char mData[0x6EC]; // The linked row readers own the record fields.
};

// In progress. A contiguous row array follows this header.
struct DatabaseStoredRows {
    unsigned int mCount;
    char mUnknown04[0x14]; // Unresolved words before the row array.

    DatabaseStoredRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return reinterpret_cast<DatabaseStoredRow*>(this + 1) + index;
        return 0;
    }
};

#endif
