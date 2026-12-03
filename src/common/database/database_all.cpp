// Comparison source for the database object. Member file boundaries are unresolved.
#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"

// An explicit lookup omits the fallback record.
int cDatabaseIndex::FindIndex(unsigned int key) const
{
    int index = -1;
    int first = -1;
    mLookup->FindValues(first, index, key);
    int found = -1;
    if (index >= 0 && key != mFallbackKey)
        found = index;
    return found;
}

// Use the fallback record when the requested key is absent, then fall back to row zero.
int cDatabaseIndex::FindIndexOrDefault(unsigned int key) const
{
    int first = -1;
    int index = -1;
    mLookup->FindValues(first, index, key);
    if (index < 0) {
        mLookup->FindValues(first, index, mFallbackKey);
        if (index < 0)
            index = 0;
    }
    return index;
}

// Hashes the string assembled by the qualified table-key caller.
unsigned int HashQualifiedTableKey(const char* text, int length)
{
    return HashString(text, length);
}

// Hashes the caller-provided table key.
unsigned int HashTableKey(const char* text, int length)
{
    return HashString(text, length);
}

// An unrecognized table selector has no rows.
unsigned int cDatabaseTableManager::CountRows(int table) const
{
    switch (table) {
    case 0: return CountTable0Rows();
    case 1: return CountTable1Rows();
    case 2: return CountTable2Rows();
    case 3: return CountTable3Rows();
    case 4: return CountTable4Rows();
    default: return 0;
    }
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable0Rows() const
{
    if (!fn_800A883C(&mTable0))
        return 0;
    return fn_800A883C(&mTable0)->GetCount();
}

// The manager table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountManagerRows() const
{
    if (!fn_800A883C(&mManagerTable))
        return 0;
    return fn_800A883C(&mManagerTable)->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable1Rows() const
{
    if (!fn_800A883C(&mTable1))
        return 0;
    return fn_800A883C(&mTable1)->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable2Rows() const
{
    if (!fn_800A883C(&mTable2))
        return 0;
    return fn_800A883C(&mTable2)->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable3Rows() const
{
    if (!fn_800A883C(&mTable3))
        return 0;
    return fn_800A883C(&mTable3)->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable4Rows() const
{
    if (!fn_800A883C(&mTable4))
        return 0;
    return fn_800A883C(&mTable4)->GetCount();
}

extern "C" unsigned int fn_80071784(const cDatabaseIndex* index, int row);

// Use the same table selector as CountRows.
unsigned int cDatabaseTableManager::GetRowKey(int table, int row) const
{
    switch (table) {
    case 0: return GetTable0RowKey(row);
    case 1: return GetTable1RowKey(row);
    case 2: return GetTable2RowKey(row);
    case 3: return GetTable3RowKey(row);
    case 4: return GetTable4RowKey(row);
    default: return 0;
    }
}

// Each descriptor looks up row keys in its own index, independent of the other tables.
unsigned int cDatabaseTableManager::GetTable0RowKey(int row) const
{
    return fn_80071784(mTable0.mIndex, row);
}

unsigned int cDatabaseTableManager::GetManagerRowKey(int row) const
{
    return fn_80071784(mManagerTable.mIndex, row);
}

unsigned int cDatabaseTableManager::GetTable1RowKey(int row) const
{
    return fn_80071784(mTable1.mIndex, row);
}

unsigned int cDatabaseTableManager::GetTable2RowKey(int row) const
{
    return fn_80071784(mTable2.mIndex, row);
}

unsigned int cDatabaseTableManager::GetTable3RowKey(int row) const
{
    return fn_80071784(mTable3.mIndex, row);
}

unsigned int cDatabaseTableManager::GetTable4RowKey(int row) const
{
    return fn_80071784(mTable4.mIndex, row);
}

// Reads the row count from the second descriptor for table 0.
unsigned int cDatabaseTableManager::CountTable0SecondaryRows() const
{
    if (!fn_800A883C(&mTable0Storage))
        return 0;
    return fn_800A883C(&mTable0Storage)->GetCount();
}

// Reads the row count from the second descriptor for table 1.
unsigned int cDatabaseTableManager::CountTable1SecondaryRows() const
{
    if (!fn_800A883C(&mTable1Storage))
        return 0;
    return fn_800A883C(&mTable1Storage)->GetCount();
}

// Reads the row count from the second descriptor for table 2.
unsigned int cDatabaseTableManager::CountTable2SecondaryRows() const
{
    if (!fn_800A883C(&mTable2Storage))
        return 0;
    return fn_800A883C(&mTable2Storage)->GetCount();
}

// Reads the row count from the second descriptor for table 3.
unsigned int cDatabaseTableManager::CountTable3SecondaryRows() const
{
    if (!fn_800A883C(&mTable3Storage))
        return 0;
    return fn_800A883C(&mTable3Storage)->GetCount();
}

// Reads the row count from the second descriptor for table 4.
unsigned int cDatabaseTableManager::CountTable4SecondaryRows() const
{
    if (!fn_800A883C(&mTable4Storage))
        return 0;
    return fn_800A883C(&mTable4Storage)->GetCount();
}

// An unloaded auxiliary table has zero rows.
unsigned int cDatabaseTableManager::CountAuxiliaryTableRows() const
{
    if (!fn_800A883C(&mAuxiliaryTable))
        return 0;
    return fn_800A883C(&mAuxiliaryTable)->GetCount();
}

// An unloaded extended table has zero rows.
unsigned int cDatabaseTableManager::CountExtendedTableRows() const
{
    if (!fn_800A883C(&mExtendedTable))
        return 0;
    return fn_800A883C(&mExtendedTable)->GetCount();
}

// Checks whether the key is present in the auxiliary table.
bool cDatabaseTableManager::HasAuxiliaryKey(unsigned int key) const
{
    int index;
    if (fn_800A883C(&mAuxiliaryTable)->Find(index, key))
        return true;
    return false;
}

// Checks whether the key is present in the extended table.
bool cDatabaseTableManager::HasExtendedKey(unsigned int key) const
{
    int index;
    if (fn_800A883C(&mExtendedTable)->Find(index, key))
        return true;
    return false;
}

// The extended table uses its configured fallback when the key is missing.
int cDatabaseTableManager::FindExtendedRowOrDefault(unsigned int key) const
{
    return mExtendedTable.mIndex->FindIndexOrDefault(key);
}
