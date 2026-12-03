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

// In progress. The table's storage pointer is at +0x08.
class cDatabaseRowTable {
public:
    void CopyRowLabel(unsigned int row, unsigned short* text, unsigned int capacity) const;
    void SetRowLabel(unsigned int row, const unsigned short* text);
    DatabaseStoredRow* GetRow(unsigned int row) const;
    void SetRowWord(unsigned int row, int field, unsigned int value);
    unsigned int GetRowColumn(unsigned int row, int field) const;
    unsigned int GetRowWord(unsigned int row, int field) const;
    void UpdateRowColumn(unsigned int row, int field, unsigned int value);
    void AccumulateRowCounters(unsigned int row, unsigned int amount);
    int SetRowStatusFlag(unsigned int row, int field);

private:
    char mUnknown00[8]; // Unresolved leading fields.
    DatabaseStoredRows* mRows;
};

#endif
