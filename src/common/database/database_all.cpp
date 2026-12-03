// Comparison source for the database object. Member file boundaries are unresolved.
#include "common/database/databasedescriptorops.h"
#include "common/database/databaseindex.h"
#include "common/database/databaserows.h"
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

extern "C" void fn_8059AC80(DatabaseStoredRow* row, unsigned short* text, unsigned int capacity);
extern "C" void fn_8059AC0C(DatabaseStoredRow* row, const unsigned short* text, unsigned int length);
extern "C" void fn_8059BCD4(DatabaseStoredRow* row, int field, unsigned int value);
extern "C" unsigned int fn_8059B988(const DatabaseStoredRow* row, int field);
extern "C" unsigned int fn_8059BAA4(const DatabaseStoredRow* row, int field);
extern "C" void fn_8059BCF0(DatabaseStoredRow* row, int field, unsigned int value);
extern "C" void fn_8059BD58(DatabaseStoredRow* row, unsigned int amount);
extern "C" int fn_8059D5C4(DatabaseStoredRow* row, int field);

// The record copier may refresh a fallback label before filling the caller's buffer.
void cDatabaseTableManager::CopyRowLabel(unsigned int row, unsigned short* text,
                                          unsigned int capacity) const
{
    fn_8059AC80(mRows->GetRow(row), text, capacity);
}

// Lets the record writer determine the label length from its terminator.
void cDatabaseTableManager::SetRowLabel(unsigned int row, const unsigned short* text)
{
    fn_8059AC0C(mRows->GetRow(row), text, 0);
}

// Missing row indices have no record.
DatabaseStoredRow* cDatabaseTableManager::GetRow(unsigned int row) const
{
    return mRows->GetRow(row);
}

// Forwards the scalar field and its replacement value to the record writer.
void cDatabaseTableManager::SetRowWord(unsigned int row, int field, unsigned int value)
{
    fn_8059BCD4(mRows->GetRow(row), field, value);
}

// Returns the numeric column selected by the record reader.
unsigned int cDatabaseTableManager::GetRowColumn(unsigned int row, int field) const
{
    return fn_8059B988(mRows->GetRow(row), field);
}

// Reads the separate word field through its selector.
unsigned int cDatabaseTableManager::GetRowWord(unsigned int row, int field) const
{
    return fn_8059BAA4(mRows->GetRow(row), field);
}

// Forwards the column and supplied value to the existing update operation.
void cDatabaseTableManager::UpdateRowColumn(unsigned int row, int field, unsigned int value)
{
    fn_8059BCF0(mRows->GetRow(row), field, value);
}

// Passes the same increment to the record's paired counter update.
void cDatabaseTableManager::AccumulateRowCounters(unsigned int row, unsigned int amount)
{
    fn_8059BD58(mRows->GetRow(row), amount);
}

// Returns the existing status operation's result for the selected row.
int cDatabaseTableManager::SetRowStatusFlag(unsigned int row, int field)
{
    return fn_8059D5C4(mRows->GetRow(row), field);
}

// Clears allocated rows and resets the active count for table 0.
extern "C" void ResetDatabaseTable0Rows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 0, using its fallback when needed.
extern "C" void ResetDatabaseTable0Row(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 0.
extern "C" void ReleaseDatabaseTable0(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 0's secondary descriptor.
extern "C" void ResetDatabaseTable0StorageRows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 0's secondary descriptor, using its fallback when needed.
extern "C" void ResetDatabaseTable0StorageRow(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 0's secondary descriptor.
extern "C" void ReleaseDatabaseTable0Storage(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 1.
extern "C" void ResetDatabaseTable1Rows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 1, using its fallback when needed.
extern "C" void ResetDatabaseTable1Row(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 1.
extern "C" void ReleaseDatabaseTable1(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 1's secondary descriptor.
extern "C" void ResetDatabaseTable1StorageRows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 1's secondary descriptor, using its fallback when needed.
extern "C" void ResetDatabaseTable1StorageRow(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 1's secondary descriptor.
extern "C" void ReleaseDatabaseTable1Storage(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 2.
extern "C" void ResetDatabaseTable2Rows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 2, using its fallback when needed.
extern "C" void ResetDatabaseTable2Row(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 2.
extern "C" void ReleaseDatabaseTable2(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 2's secondary descriptor.
extern "C" void ResetDatabaseTable2StorageRows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 2's secondary descriptor, using its fallback when needed.
extern "C" void ResetDatabaseTable2StorageRow(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 2's secondary descriptor.
extern "C" void ReleaseDatabaseTable2Storage(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 3.
extern "C" void ResetDatabaseTable3Rows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 3, using its fallback when needed.
extern "C" void ResetDatabaseTable3Row(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 3.
extern "C" void ReleaseDatabaseTable3(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 3's secondary descriptor.
extern "C" void ResetDatabaseTable3StorageRows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 3's secondary descriptor, using its fallback when needed.
extern "C" void ResetDatabaseTable3StorageRow(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 3's secondary descriptor.
extern "C" void ReleaseDatabaseTable3Storage(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 4.
extern "C" void ResetDatabaseTable4Rows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 4, using its fallback when needed.
extern "C" void ResetDatabaseTable4Row(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 4.
extern "C" void ReleaseDatabaseTable4(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}

// Clears allocated rows and resets the active count for table 4's secondary descriptor.
extern "C" void ResetDatabaseTable4StorageRows(DatabaseTableDescriptor* table)
{
    ClearDatabaseDescriptorRows(table);
}

// Clears one row in table 4's secondary descriptor, using its fallback when needed.
extern "C" void ResetDatabaseTable4StorageRow(DatabaseTableDescriptor* table, unsigned int key)
{
    ClearDatabaseDescriptorRow(table, key);
}

// Releases the hash table and row index for table 4's secondary descriptor.
extern "C" void ReleaseDatabaseTable4Storage(DatabaseTableDescriptor* table)
{
    ReleaseDatabaseDescriptorStorage(table);
}
