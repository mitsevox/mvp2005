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
