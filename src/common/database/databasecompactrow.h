// databasecompactrow.h: an email as the database keeps it, and the inbox of 32 of them. The file name
// is ours.
#ifndef DATABASE_COMPACT_ROW_H
#define DATABASE_COMPACT_ROW_H

class DatabaseBufferTransfer;

// In progress. The linked operations manage five payload words and the native vtable at +0x14.
struct DatabaseCompactRow {
    DatabaseCompactRow() { Clear(); }
    virtual ~DatabaseCompactRow() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Clear();
    void SetExpiry(int expiry);
    unsigned short GetDay() const { return mTiming.mDay; }
    unsigned short GetExpiry() const { return mTiming.mExpiry; }
    void SetReply() { mFlags.mReply = 1; }
    int GetKind() const { return mFlags.mKind; }
    unsigned int GetFirstWord() const { return mFirstWord; }
    unsigned int GetSecondWord() const { return mSecondWord; }
    unsigned int GetThirdWord() const { return mThirdWord; }
    int GetCodeX() const { return mFlags.mCodeX; }
    int GetCodeY() const { return mFlags.mCodeY; }
    int GetCodeU() const { return mFlags.mCodeU; }
    int GetCodeV() const { return mFlags.mCodeV; }
    // An injury takes both the X and Y codes, the low six bits first.
    int GetInjury() const
    {
        int low = mFlags.mCodeX;
        int high = mFlags.mCodeY;
        return (high << 6) | low;
    }

    unsigned int mFirstWord; // Three opaque payload words.
    unsigned int mSecondWord;
    unsigned int mThirdWord;
    struct Flags {
        unsigned int mExpires : 1;
        unsigned int mReply : 1;
        unsigned int mKind : 6;
        unsigned int mCodeX : 6;
        unsigned int mCodeY : 6;
        unsigned int mCodeU : 6;
        unsigned int mCodeV : 6;
    } mFlags;
    struct Timing {
        unsigned short mDay;
        unsigned short mExpiry;
    } mTiming;
};

// Packs five codes into the same row layout as its base.
struct DatabasePackedCodesRow : DatabaseCompactRow {
    DatabasePackedCodesRow(const DatabaseCompactRow& row);
    DatabasePackedCodesRow(int code);
    DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                           unsigned int thirdWord, signed char second, signed char third,
                           signed char fourth, signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, unsigned int secondWord,
                           unsigned int thirdWord, short codes, signed char fourth,
                           signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                           short secondWordHigh, unsigned int thirdWord,
                           short codes, signed char fourth, signed char fifth, int timing);
    DatabasePackedCodesRow(int first, unsigned int firstWord, short secondWord,
                           short secondWordHigh, unsigned int thirdWord,
                           signed char second, signed char third, signed char fourth,
                           signed char fifth, int timing);
};

// The thirty-two compact rows begin after the active count.
struct DatabaseCompactRows {
    unsigned int mCount;
    DatabaseCompactRow mRows[32];

    DatabaseCompactRows() { Clear(); }
    void Clear();
    int Add(const DatabaseCompactRow* row);
    void Remove(unsigned int row);
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    DatabaseCompactRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return mRows + index;
        return 0;
    }
};

#endif
