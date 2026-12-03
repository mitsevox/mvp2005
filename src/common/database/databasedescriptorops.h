#ifndef DATABASE_DESCRIPTOR_OPS_H
#define DATABASE_DESCRIPTOR_OPS_H

#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/corelib/hashtable.h"

extern "C" void fn_800716BC(cDatabaseIndex* index);

// In progress. The backing array holds opaque full-width row records.
class DatabaseWideRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseWideRowIndex();
    virtual void ClearRow(unsigned int row);

private:
    struct Row {
        char mUnknown00[0x30]; // Contents owned by the unmodeled row readers.
    };
    Row* mRows;
};

// In progress. Existing database readers own these eight bytes.
struct DatabaseCompactIndexRow {
    DatabaseCompactIndexRow& CopyFrom(const DatabaseCompactIndexRow& other);

    char mUnknown00[8]; // Layout within the record is unmodeled.
};

// In progress. This index uses eight-byte backing records and supplies default typed accessors.
class DatabaseCompactRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseCompactRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual float ReadFloat(int field, unsigned int row);
    virtual void WriteInt(int field, unsigned int row, int value);

    DatabaseCompactIndexRow* GetRow(unsigned int row);
    const DatabaseCompactIndexRow* GetRow(unsigned int row) const;

private:
    DatabaseCompactIndexRow* mRows;
};

// In progress. The backing array holds 20-byte records.
class DatabaseAuxiliaryMainRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseAuxiliaryMainRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);

private:
    struct Row {
        char mUnknown00[0x14]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryTailRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseAuxiliaryTailRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);

private:
    struct Row {
        char mUnknown00[0xC]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryPairRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseAuxiliaryPairRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);

private:
    struct Row {
        char mUnknown00[0xC]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 12-byte records.
class DatabaseAuxiliaryGroupRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseAuxiliaryGroupRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);

private:
    struct Row {
        char mUnknown00[0xC]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 60-byte records.
class DatabaseExtendedMainRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseExtendedMainRowIndex();
    virtual void ClearRow(unsigned int row);

private:
    struct Row {
        char mUnknown00[0x3C]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 16-byte records.
class DatabaseExtendedSideRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseExtendedSideRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* source, int length);

private:
    struct Row {
        char mUnknown00[0x10]; // Storage interpreted by the retained row readers.
    };
    Row* mRows;
};

// In progress. The backing array holds 28-byte records.
class DatabaseRow28Index : public cDatabaseIndex {
public:
    virtual ~DatabaseRow28Index();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteText(int field, unsigned int row, const char* source, int length);

private:
    struct Row {
        unsigned short mWord;
        unsigned int mFlag : 1;
        unsigned int mUnknownFlagBits : 7;
        char mFirstText[11];
        char mSecondText[14];
    };
    Row* mRows;
};

// In progress. The lookup index owns four consecutive byte columns per row.
class DatabaseLookupByteRowIndex : public cDatabaseIndex {
public:
    virtual ~DatabaseLookupByteRowIndex();
    virtual void ClearRow(unsigned int row);
    virtual int GetFieldMaximum(int field);
    virtual int GetFieldMinimum(int field);
    virtual int ReadInt(int field, unsigned int row);
    virtual char* ReadText(int field, unsigned int row, char* output);
    virtual void WriteInt(int field, unsigned int row, int value);
    virtual void WriteText(int field, unsigned int row, const char* text, int length);

private:
    struct Row {
        unsigned char mBytes[4];
    };
    Row* mRows;
};

// In progress. This record owns the inline bytes used by the database buffer helpers.
struct DatabaseRecordBuffer {
    void ClearBytes();
    DatabaseRecordBuffer& CopyFrom(const DatabaseRecordBuffer& other);

    unsigned int mKey;
    int mCachedValue;
    unsigned int mUnknown08;
    unsigned int mUnknown0C;
    unsigned int mUnknown10;
    unsigned int mUnknown14;
    char mUnknown18[4];
    char mBytes[128];
};

// Clears all allocated rows before resetting the hash table's active range.
inline void ClearDatabaseDescriptorRows(DatabaseTableDescriptor* table)
{
    if (table->mIndex)
        fn_800716BC(table->mIndex);
    if (table->mState)
        table->mState->ResetCount();
}

// Uses the fallback row when the requested key is missing.
inline void ClearDatabaseDescriptorRow(DatabaseTableDescriptor* table, unsigned int key)
{
    if (table->mIndex)
        table->mIndex->ClearRow(table->mIndex->FindIndexOrDefault(key));
}

// Removes a found key after clearing its row. Missing keys leave both stores alone.
inline int EraseDatabaseDescriptorRow(DatabaseTableDescriptor* table, unsigned int key)
{
    int row = table->mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        table->mIndex->ClearRow(row);
        table->mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Releases the two owned stores independently and clears each pointer.
inline void ReleaseDatabaseDescriptorStorage(DatabaseTableDescriptor* table)
{
    if (table->mState) {
        delete table->mState;
        table->mState = 0;
    }
    if (table->mIndex) {
        delete table->mIndex;
        table->mIndex = 0;
    }
}

#endif
