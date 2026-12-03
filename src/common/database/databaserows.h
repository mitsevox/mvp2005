#ifndef DATABASE_ROWS_H
#define DATABASE_ROWS_H

#include "realcore/realmath.h"

class cHashTable;
class DatabaseBufferTransfer;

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

    // Addresses an existing row after the caller checks its index.
    DatabaseStoredRow* GetRowUnchecked(unsigned int index)
    {
        return reinterpret_cast<DatabaseStoredRow*>(this + 1) + index;
    }

    DatabaseStoredRow* GetRow(unsigned int index)
    {
        if (index < mCount)
            return GetRowUnchecked(index);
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
    unsigned int mFirstWord;
    unsigned int mSecondWord;
    unsigned short mTag;
    char mUnknown0A[2]; // Bytes after the tag remain unresolved.
};

// In progress. The native vtable pointer follows the two companion lists.
struct DatabaseLinkStore {
    DatabaseLinkRow mRows[30];
    unsigned int mLinkCount;       // 0x528
    DatabaseLinkCompanionRow mFirstList[30];
    unsigned int mFirstListCount;  // 0x694
    DatabaseLinkCompanionRow mSecondList[30];
    unsigned int mSecondListCount; // 0x800
};

extern "C" {
void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                   unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag);
unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                               unsigned int section);
unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                           unsigned int section, unsigned int index);
unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row);
unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row);
}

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

// The list stores byte indexes into the row's shared word array.
struct DatabaseIndexedWordList {
    unsigned char* mIndexes;
    unsigned int mCount;
    unsigned int mCapacity;
    char mUnknown0C[8]; // Remaining list metadata is unresolved.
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

// In progress. Keyed access selects one 480-byte row.
struct DatabaseIndexedRow {
    unsigned int* mWords;
    unsigned int mWordCount;
    char mUnknown008[12]; // Storage between the backing word count and sequence indexes.
    unsigned char* mSequenceIndexes;
    char mUnknown018[8]; // Storage between the sequence indexes and cursor.
    unsigned int mSequencePosition;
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
unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row);
unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position);
void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row);
int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row);
void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                       unsigned int position, unsigned char index);
}

#endif
