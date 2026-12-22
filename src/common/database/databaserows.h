#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

#include "realcore/realmath.h"

class cHashTable;
class DatabaseBufferTransfer;

// In progress. Each entry transfers its prefix, text and packed attributes separately.
struct DatabaseStoredSectionText {
    unsigned short mPrefix;
    unsigned short mText[15];
    union {
        unsigned int mWord;
        struct {
            unsigned int mYearOffset : 8;
            unsigned int mField1 : 5;
            unsigned int mField2 : 3;
            unsigned int mField3 : 5;
            unsigned int : 11; // Remaining attribute bits are unresolved.
        } mFields;
    } mAttributes;
    const void* mDispatchTable;
};

// In progress. The shorter entry transfers a halfword and a word.
struct DatabaseStoredSectionWords {
    unsigned short mFirstWord;
    char mUnknown02[2]; // Bytes between the two transferred fields are unresolved.
    unsigned int mSecondWord;
    const void* mDispatchTable;
};

// In progress. The linked payload operations own these bytes.
struct DatabaseStoredRowPayload {
    unsigned int mUnknown[0x54C / sizeof(unsigned int)]; // Payload fields are unresolved here.
};

// In progress. Stored fields and section records use a fixed 0x6EC-byte stride.
struct DatabaseStoredRow {
    unsigned short mLabel[9];
    char mUnknown12[2]; // Unresolved bytes before the packed columns.
    unsigned char mColumnStorage[0x20]; // Packed columns transferred as one span.
    unsigned int mLabelWord;
    unsigned int mFlags; // 0x38. The high bit marks a changed row.
    unsigned short mSectionCounts[11];
    char mUnknown52[2]; // Bytes between the count and status groups are unresolved.
    unsigned int mPrimaryWord54;
    unsigned int mPrimaryWord58;
    unsigned int mPrimaryWord5C;
    unsigned int mStatusFlags;
    unsigned int mSecondaryFlags;
    unsigned int mExtendedFlags;
    unsigned int mTailFlags;
    int mBitWords[4];
    DatabaseStoredSectionText mTextEntries[6];
    DatabaseStoredSectionWords mWordEntries[4];
    DatabaseStoredRowPayload mPayload;
};

// In progress. Four fixed rows follow the header and precede the replacement selector.
struct DatabaseStoredRows {
    unsigned int mCount;
    int mSelectedRow;       // 0x04. Negative one denotes no selection.
    char mUnknown08[0x10]; // Transferred fields before the row array are unresolved.
    DatabaseStoredRow mRows[4];
    int mReplacementRow; // Negative one permits appending a row.

    // Addresses an existing row after the caller checks its index.
    DatabaseStoredRow* GetRowUnchecked(unsigned int index)
    {
        return mRows + index;
    }

    DatabaseStoredRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return GetRowUnchecked(index);
        return 0;
    }
};

// In progress. The native scalar store transfers the selector's word and five others.
struct DatabaseScalarStore {
    unsigned int mValue;
    unsigned int mOtherWords[5]; // The individual meanings of these words are unresolved.
    const void* mDispatchTable;
};

// In progress. The 16-bit label is transferred separately from the two metadata bytes.
struct DatabaseLabelRow {
    unsigned short mText[9];
    char mUnknown12[2]; // These bytes are cleared with the label but excluded from its transfer.
    unsigned char mByte14;
    unsigned char mByte15;
    char mUnknown16[2]; // Bytes between the metadata and stored word are unresolved.
    unsigned int mWord; // 0x18
    const void* mDispatchTable;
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

extern "C" {
void WriteDatabaseScalar(DatabaseScalarStore* store, int field, unsigned int word);
unsigned int ReadDatabaseScalar(const DatabaseScalarStore* store, int field);
void WriteDatabaseStoredRowLabel(DatabaseStoredRow* row, const unsigned short* text, unsigned int length);
int GetDatabaseStoredSectionCapacity(const DatabaseStoredRow* row, int section);
int GetDatabaseStoredSectionType(const DatabaseStoredRow* row, int section);
void CopyDatabaseStoredRowSectionText(const DatabaseStoredRow* row, int section, int index, unsigned short* output, int forwardedValue);
unsigned int CountDatabaseStoredSectionEntries(const DatabaseStoredRow* row, int section);
unsigned int ReadDatabaseStoredLabelWord(const DatabaseStoredRow* row, int field);
void WriteDatabaseStoredLabelWord(DatabaseStoredRow* row, int field, unsigned int value);
void AccumulateDatabaseStoredColumn(DatabaseStoredRow* row, int field, unsigned int value);
int SetDatabaseStoredRowStatusFlag(DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowStatusFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowSecondaryFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowTailFlag(const DatabaseStoredRow* row, int field);
unsigned int CountDatabaseStoredRowPrimaryFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowSecondaryFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowExtendedFlags(const DatabaseStoredRow* row);
unsigned int CountDatabaseStoredRowTailFlags(const DatabaseStoredRow* row);
void SetDatabaseStoredRowBit(DatabaseStoredRow* row, unsigned int bit);
int TestDatabaseStoredRowBit(const DatabaseStoredRow* row, unsigned int bit);
DatabaseStoredRowPayload* GetDatabaseStoredRowPayload(DatabaseStoredRow* row);
int StoreDatabaseRowLabelAndWord(DatabaseStoredRows* rows, const unsigned short* text, unsigned int word);
void CopyDatabaseLabelRowText(const DatabaseLabelRow* row, unsigned short* text, unsigned int capacity);
void ClearDatabaseLabelRow(DatabaseLabelRow* row);
void ClearDatabaseLabelRows(DatabaseLabelRows* rows);
int AppendDatabaseLabelRow(DatabaseLabelRows* rows, const unsigned short* text);
unsigned int fn_8059B988(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowExtendedFlag(const DatabaseStoredRow* row, int field);
int ReadDatabaseStoredRowPrimaryFlag(const DatabaseStoredRow* row, int field);
}

// In progress. Each section holds three indexed words and an independent key.
struct DatabaseLinkSection {
    unsigned int mWords[3];
    unsigned char mCount;
    char mUnknown0D[3]; // Bytes between the count and key remain unresolved.
    unsigned int mKey;
};

// In progress. The transfer copies the two sections and tag separately.
struct DatabaseLinkRow {
    DatabaseLinkRow();

    unsigned short mTag;
    char mUnknown02[2]; // Bytes between the tag and first section are unresolved.
    DatabaseLinkSection mSections[2];
};

// In progress. The two companion lists share this record layout.
struct DatabaseLinkCompanionRow {
    DatabaseLinkCompanionRow();

    unsigned int mFirstWord;
    unsigned int mSecondWord;
    unsigned short mTag;
    char mUnknown0A[2]; // Bytes after the tag remain unresolved.
};

// In progress. The primary links and both companion lists serialize through one virtual slot.
struct DatabaseLinkStore {
    DatabaseLinkStore();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    DatabaseLinkRow mRows[30];
    unsigned int mLinkCount;       // 0x528
    DatabaseLinkCompanionRow mFirstList[30];
    unsigned int mFirstListCount;  // 0x694
    DatabaseLinkCompanionRow mSecondList[30];
    unsigned int mSecondListCount; // 0x800
};

extern "C" {
void fn_8059A580(DatabaseLinkStore* store);
void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                   unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag);
unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                               unsigned int section);
unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                           unsigned int section, unsigned int index);
unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row);
void WriteDatabaseLinkRowKeysAndTag(DatabaseLinkRow* row, unsigned int firstWord, unsigned int secondWord, unsigned short tag);
unsigned int GetDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row);
int HasDatabaseFirstLinkListFirstWord(const DatabaseLinkStore* store, unsigned int word);
unsigned int GetDatabaseSecondLinkListFirstWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row);
}

// In progress. The linked operations manage five payload words and the native vtable at +0x14.
struct DatabaseCompactRow {
    DatabaseCompactRow() { Clear(); }
    DatabaseCompactRow(const DatabaseCompactRow& row);
    virtual ~DatabaseCompactRow() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    void Clear();
    void SetExpiry(int expiry);
    unsigned short GetDay() const { return mTiming.mDay; }
    void SetReply() { mReply = 1; }
    int GetKind() const { return mKind; }
    unsigned int GetFirstWord() const { return mWords[0]; }
    unsigned int GetSecondWord() const { return mWords[1]; }
    unsigned int GetThirdWord() const { return mWords[2]; }
    int GetCodeX() const { return mCodeX; }
    int GetCodeY() const { return mCodeY; }
    int GetCodeU() const { return mCodeU; }
    int GetCodeV() const { return mCodeV; }
    // An injury takes both the X and Y codes, the low six bits first.
    int GetInjury() const
    {
        int low = mCodeX;
        int high = mCodeY;
        return (high << 6) | low;
    }

    unsigned int mWords[3]; // Opaque payload words.
    union {
        unsigned int mFlags;
        struct {
            unsigned int mExpires : 1;
            unsigned int mReply : 1;
            unsigned int mKind : 6;
            unsigned int mCodeX : 6;
            unsigned int mCodeY : 6;
            unsigned int mCodeU : 6;
            unsigned int mCodeV : 6;
        };
    };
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
    virtual ~DatabasePackedCodesRow();
};

// The thirty-two compact rows begin after the active count.
struct DatabaseCompactRows {
    unsigned int mCount;
    DatabaseCompactRow mRows[32];

    void Clear();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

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

struct cPitchHistory;

// The log of the pitches thrown in a game. In progress: most of its layout is unknown.
class DatabaseCountedRecords {
public:
    DatabaseCountedRecords();
    int ResolveIndex(int index) const;
    int GetSecondId(int index) const;
    int GetFirstId(int index) const;
    unsigned int GetThreeBitCode(int index) const;
    unsigned int GetFourBitCode(int index) const;
    COORD2 GetCoordinates(int index) const;

    // How much the pitcher has been repeating himself, from 0 to 1; 0 for a computer's team.
    float GetPitchRepetition();
    // How many pitches side has thrown, and which side of the plate they went to on average: more
    // than 0 for one side and less for the other, turned around for one hand of batter.
    void GetAveragePitchSide(int side, int* pitches, float* average);
    // How many batters have been hit by a pitch.
    int CountHitBatters();

    // The pitch being logged was wide on purpose and does not go in the history.
    void SkipPitch() { mSkipPitch = 1; }

    char mUnknown00[8]; // The active count at +4 is separate from the last index.
    int mLastIndex;
    char mHistoryStorage[0xF50]; // 0xC a cPitchHistory
    DatabaseCountedRecord* mRecords;
    char mPadF60[0x7E8]; // 0xF60 the results of the game's plays, layout unknown
    float mPitchRepetition; // 0x1748 1 to 1.2, more for each recent pitch like the last one
    int mUnk174C;           // 0x174C set when the same pitch comes again and again
    int mSkipPitch;         // 0x1750
};

// The list stores byte indexes into the row's shared word array.
struct DatabaseIndexedWordList {
    unsigned char* mIndexes;
    unsigned int mCount;
    unsigned int mCapacity;
    unsigned int mUnknown0C; // Reset clears this word. Its role is unresolved.
    char mUnknown10[4]; // Unresolved final list word.
};

// The ten byte positions and nine mapped positions share a fixed 48-byte record.
struct DatabaseIndexedRowSection {
    unsigned char mIndexes[10];
    char mUnknown0A[2]; // Bytes between the indexes and mapped values.
    unsigned int mMappings[9];
};

// Both values belong to a single pair in a tail group.
struct DatabaseIndexedWordPair {
    unsigned int mFirst;
    unsigned int mSecond;
};

// The sequence stores byte indexes into the row's shared backing words.
struct DatabaseIndexedSequence {
    unsigned char* mIndexes;
    unsigned int mCount;
    char mUnknown08[4]; // Unresolved sequence metadata.
    unsigned int mPosition;
};

// In progress. Keyed access selects one 480-byte row.
struct DatabaseIndexedRow {
    unsigned int* mWords;
    unsigned int mWordCount;
    unsigned int mWordCapacity;
    unsigned int mUnknown00C; // Reset clears this word. Its role is unresolved.
    char mUnknown010[4]; // Unresolved word before the sequence.
    DatabaseIndexedSequence mSequence;
    char mUnknown024[4]; // Word between the cursor and the first list.
    DatabaseIndexedWordList mLists[4];
    char mUnknown078[120]; // Storage between the lists and sections.
    DatabaseIndexedRowSection mSections[4];
    DatabaseIndexedWordPair mPairs[2][2];
    unsigned int mTailWords[3];

    virtual ~DatabaseIndexedRow();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
};

// An entry stores five words. The third and fourth are signed.
struct DatabasePayloadEntry {
    unsigned int mFirstWord;
    unsigned int mSecondWord;
    int mThirdWord;
    int mFourthWord;
    unsigned int mFifthWord;
};

// In progress. The entry count and high flag follow the two arrays.
struct DatabasePayloadRow {
    DatabasePayloadRow();

    unsigned int mWords[10][10];
    DatabasePayloadEntry mEntries[25];
    unsigned int mHighFlag : 1;
    unsigned int mEntryCount : 5;
    unsigned int mUnknownFlags : 26; // Remaining packed flags are unresolved.
};

// Owns the backing payload rows released by the descriptor.
struct DatabasePayloadStore {
    explicit DatabasePayloadStore(unsigned int capacity);
    virtual ~DatabasePayloadStore();
    virtual void ClearRow(unsigned int row);
    virtual void LoadFromText();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void ClearRows();
    DatabasePayloadRow* GetRowArray() const { return mRows; }

private:
    unsigned int mCapacity;
    DatabasePayloadRow* mRows;
};

extern "C" {
unsigned int ReadDatabasePayloadRowWord(const DatabasePayloadStore* store, int forwarded,
                                       unsigned int row, unsigned char field);
void WriteDatabasePayloadRowWord(DatabasePayloadStore* store, int forwarded, unsigned int row,
                                 unsigned char field, unsigned int word);
unsigned int GetDatabasePayloadHighFlag(const DatabasePayloadStore* store, int forwarded);
void SetDatabasePayloadHighFlag(DatabasePayloadStore* store, int forwarded, int enabled);
unsigned int CountDatabasePayloadEntries(const DatabasePayloadStore* store, int forwarded);
unsigned int GetDatabasePayloadEntryFirstWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
unsigned int GetDatabasePayloadEntrySecondWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
int GetDatabasePayloadEntryThirdWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
int GetDatabasePayloadEntryFourthWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
unsigned int GetDatabasePayloadEntryFifthWord(const DatabasePayloadStore* store, int forwarded, unsigned int entry);
void ResetDatabasePayloadEntries(DatabasePayloadStore* store, int forwarded);
void AppendDatabasePayloadEntry(DatabasePayloadStore* store, int forwarded, unsigned int firstWord,
                                unsigned int secondWord, int thirdWord, unsigned int fifthWord, int fourthWord);
}

// In progress. The retained lookup uses the hash pointer at +0x04.
struct DatabaseIndexedRowStore {
    DatabaseIndexedRowStore(const char* sourceName, cHashTable* lookup, unsigned int rowCount);
    virtual ~DatabaseIndexedRowStore();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual unsigned int CalculateChecksum() const;

    int FindRowIndex(unsigned int key) const;
    void ResetStorage();

private:
    char mUnknown000[4]; // First store word is unresolved.
    cHashTable* mLookup;
    unsigned int mCapacity;

public:
    unsigned int mCount;
    DatabaseIndexedRow* mRows;

    DatabaseIndexedRow* GetRow(unsigned int key) const;
    DatabaseIndexedRow* GetOrInsertRow(unsigned int key);

private:
    char mUnknown14[0x40]; // Unmodeled fields before the native dispatch pointer at +0x54.
};

extern "C" {
void IndexedRowClearTailWords(DatabaseIndexedRow* row);
int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word);
int IndexedRowAppendTailWord(DatabaseIndexedRow* row, unsigned int word);
void IndexedRowRemoveTailWord(DatabaseIndexedRow* row, unsigned int word);
unsigned int IndexedRowCountTailWords(const DatabaseIndexedRow* row);
int IndexedRowHasTailWord(const DatabaseIndexedRow* row, unsigned int word);
int IndexedRowAppendPair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord, unsigned int secondWord);
void IndexedRowRemovePair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord);
unsigned int IndexedRowCountPairs(const DatabaseIndexedRow* row, unsigned int group);
void ClearDatabaseIndexedRowPairGroup(DatabaseIndexedRow* row, unsigned int group);
void ClearDatabaseIndexedRowPairs(DatabaseIndexedRow* row);
unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row);
unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position);
unsigned int ReadDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int position);
unsigned int ReadDatabaseIndexedRowCurrentWord(const DatabaseIndexedRow* row);
void SelectDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word);
void SetDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word, unsigned int position);
void AppendDatabaseIndexedRowSequenceWord(DatabaseIndexedRow* row, unsigned int word);
void AdvanceDatabaseIndexedRowSequence(DatabaseIndexedRow* row);
unsigned int FindDatabaseIndexedRowByteIndex(const DatabaseIndexedRow* row, unsigned int word);
int FindDatabaseIndexedRowSequenceWord(const DatabaseIndexedRow* row, unsigned int word);
void ResetDatabaseIndexedRowAt(DatabaseIndexedRowStore* rows, int index, int keepPairs);
void ResetDatabaseIndexedRow(DatabaseIndexedRow* row, int keepPairs);
void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row);
unsigned int ReadDatabaseIndexedRowFirstListWord(const DatabaseIndexedRow* row, unsigned char position);
unsigned int ReadDatabaseIndexedRowSecondListWord(const DatabaseIndexedRow* row, unsigned char position);
unsigned int ReadDatabaseIndexedRowThirdListWord(const DatabaseIndexedRow* row, unsigned char position);
unsigned int ReadDatabaseIndexedRowFourthListWord(const DatabaseIndexedRow* row, unsigned char position);
int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row);
void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                       unsigned int position, unsigned char index);
}

#endif
