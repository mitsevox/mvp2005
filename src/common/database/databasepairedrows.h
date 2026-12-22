#ifndef DATABASE_PAIRED_ROWS_H
#define DATABASE_PAIRED_ROWS_H

class DatabaseBufferTransfer;

// Stores a tag followed by two packed words.
struct DatabasePairedRowValue {
    DatabasePairedRowValue() { Clear(); }
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    unsigned int mTag;
    union {
        unsigned char mRuns; // 0x4 the runs the team scored
        unsigned int mPackedWords[2];
    };
};

// The row pairs two values with a packed four-byte header.
struct DatabasePairedRow {
    DatabasePairedRow() { Clear(); }
    DatabasePairedRow& operator=(const DatabasePairedRow& other);
    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void SetSortKey(int key);
    void SetHeaderValue(int value);
    void SetHeaderFlag(int flag);

    // In a game of the season, one team and what it did: home first.
    const DatabasePairedRowValue& GetSide(int side) const { return mValues[side]; }

    struct HeaderFields {
        unsigned short mSortKey;
        unsigned short mPackedHeaderTail;
    };
    struct HeaderBits {
        unsigned int mSortKey : 16;
        unsigned int mEncodedValue : 10;
        unsigned int mFlag : 1;
        unsigned int mCode : 5;
    };
    union {
        HeaderFields mHeaderFields;
        HeaderBits mHeaderBits;
        unsigned int mPackedHeader;
    };
    DatabasePairedRowValue mValues[2];
};

// Holds the sort key and value at the code boundary, with its fallback status.
struct DatabasePairedRowBoundary {
    int mSortKey;
    int mValue;
    int mUsedFallback;
};

// Keeps the active row count separate from the allocated capacity.
class DatabasePairedRowArray {
public:
    DatabasePairedRowArray(unsigned int capacity);
    ~DatabasePairedRowArray();
    void Clear();
    int GetLastIndex() const;
    void RebaseSortKeys(int key);
    unsigned int FindCodeBoundary() const;
    // The first row with the sort key, or -1.
    int FindSortKey(int key) const;
    DatabasePairedRowBoundary GetCodeBoundary() const;
    unsigned int Append(unsigned int firstTag, unsigned int secondTag, int sortKey, int value, int flag);
    void MarkRow(unsigned int index);
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    unsigned int GetCount() const { return mCount; }
    const DatabasePairedRow& GetRow(unsigned int index) const { return mRows[index]; }

    // The day a game of the season is on, whether it has been played, and its two teams.
    int GetDay(unsigned int game) const { return mRows[game].mHeaderFields.mSortKey; }
    bool IsPlayed(unsigned int game) const { return (mRows[game].mPackedHeader & 0x1F) != 0; }
    unsigned int GetTeam(unsigned int game, int side) const { return mRows[game].GetSide(side).mTag; }
    int GetRuns(unsigned int game, int side) const { return mRows[game].GetSide(side).mRuns; }

private:
    unsigned int mCapacity;
    unsigned int mCount;
    DatabasePairedRow* mRows;
};

#endif
