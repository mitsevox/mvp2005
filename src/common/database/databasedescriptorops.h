#ifndef DATABASE_DESCRIPTOR_OPS_H
#define DATABASE_DESCRIPTOR_OPS_H

#include "common/database/databaseindex.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/corelib/hashtable.h"

extern "C" void fn_800716BC(cDatabaseIndex* index);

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
