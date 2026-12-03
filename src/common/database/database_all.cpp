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

extern "C" const DatabaseTableState* fn_800A883C(const DatabaseTableDescriptor* descriptor);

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
    return fn_800A883C(&mTable0)->mRowCount;
}

// The manager table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountManagerRows() const
{
    if (!fn_800A883C(&mManagerTable))
        return 0;
    return fn_800A883C(&mManagerTable)->mRowCount;
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable1Rows() const
{
    if (!fn_800A883C(&mTable1))
        return 0;
    return fn_800A883C(&mTable1)->mRowCount;
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable2Rows() const
{
    if (!fn_800A883C(&mTable2))
        return 0;
    return fn_800A883C(&mTable2)->mRowCount;
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable3Rows() const
{
    if (!fn_800A883C(&mTable3))
        return 0;
    return fn_800A883C(&mTable3)->mRowCount;
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable4Rows() const
{
    if (!fn_800A883C(&mTable4))
        return 0;
    return fn_800A883C(&mTable4)->mRowCount;
}
