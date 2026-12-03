#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

#include "realcore/realmath.h"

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

// In progress. Only the word alongside the stored 16-bit label is exposed here.
struct DatabaseLabelRow {
    char mUnknown00[0x18]; // The linked label operations own the leading storage.
    unsigned int mWord;   // 0x18
    char mUnknown1C[4];   // The native vtable pointer stays opaque in this row view.
};

// The sixteen fixed-size label rows begin after the active count.
struct DatabaseLabelRows {
    unsigned int mCount;
    DatabaseLabelRow mRows[16];

    DatabaseLabelRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return mRows + index;
        return 0;
    }
};

struct DatabaseLinkRow;

// In progress. The count view ends before the native vtable pointer at +0x804.
struct DatabaseLinkStore {
    char mUnknown000[0x528];        // Linked code owns the 30 primary rows.
    unsigned int mLinkCount;       // 0x528
    char mUnknown52C[0x168];        // Linked code owns the first companion list.
    unsigned int mFirstListCount;  // 0x694
    char mUnknown698[0x168];        // Linked code owns the second companion list.
    unsigned int mSecondListCount; // 0x800
};

// In progress. The linked operations manage five payload words and the native vtable pointer.
struct DatabaseCompactRow {
    unsigned int mWords[6]; // +0x14 is the native vtable pointer. Payload fields stay opaque.
};

// The thirty-two compact rows begin after the active count.
struct DatabaseCompactRows {
    unsigned int mCount;
    DatabaseCompactRow mRows[32];

    DatabaseCompactRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return mRows + index;
        return 0;
    }
};

// The record array stores two identifiers, a coordinate and packed flags.
struct DatabaseCountedRecord {
    int mFirstId;
    int mSecondId;
    COORD2 mCoordinates;
    unsigned int mHighFlag : 1;
    unsigned int mFourBitCode : 4;
    unsigned int mThreeBitCode : 3;
    unsigned int mUnknownFlagBits : 24; // Remaining flags are unmodeled.
};

// In progress. This view exposes the last index and the owned record array.
class DatabaseCountedRecords {
public:
    int ResolveIndex(int index) const;
    int GetSecondId(int index) const;
    int GetFirstId(int index) const;
    unsigned int GetThreeBitCode(int index) const;
    unsigned int GetFourBitCode(int index) const;
    COORD2 GetCoordinates(int index) const;
private:
    char mUnknown00[8]; // The active count at +4 is separate from the last index.
    int mLastIndex;
    char mUnknown0C[0xF50]; // Other owner storage is unmodeled.
    DatabaseCountedRecord* mRecords;
};

// In progress. Keyed access advances by 0x1E0 bytes per indexed row.
struct DatabaseIndexedRow {
    unsigned int* mWords;
    char mUnknown004[0x1DC]; // Counts and lists used by the retained row operations.
};

// In progress. The retained lookup uses the hash pointer at +0x04.
struct DatabaseIndexedRowStore {
    char mUnknown000[0xC]; // Store metadata before the row count.
    unsigned int mCount;
    DatabaseIndexedRow* mRows;

    DatabaseIndexedRow* GetRow(unsigned int key) const;
};

#endif
