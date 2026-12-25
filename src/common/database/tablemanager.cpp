// tablemanager.cpp: loads each table of the database from its file on the disc, finds its rows by their
// keys and moves them to and from saved games. The path is EA's: the texts of this part name it.
#include "common/database/databasedescriptorops.h"
#include "common/database/databaselocale.h"
#include "common/assetmanager/assetmanager.h"
#include "realcore/realstd/locale.h"
#include "gamelib/gamelib.h"
#include "common/database/databaserows.h"
#include "common/database/databasetree.h"
#include "common/deleteandclear.h"
#include "realcore/realstd/ustr.h"
#include "common/database/databasepacking.h"

extern "C" DatabaseTable1Index::Row* fn_8052D9E0(DatabaseTable1Index::Row* destination,
    const DatabaseTable1StorageRow* source);

extern "C" DatabaseTable2Index::Row* fn_80530F0C(DatabaseTable2Index::Row* destination,
    const DatabaseTable2StorageRow* source);

extern "C" DatabaseTable3Index::Row* fn_8053DB30(DatabaseTable3Index::Row* destination,
    const DatabaseTable3StorageRow* source);

extern "C" DatabaseTable4Index::Row* fn_805997C4(DatabaseTable4Index::Row* destination,
    const DatabaseTable4StorageRow* source);

extern "C" void fn_8053BEC8(DatabaseIndexedRowStore* store);

// The text files of the menus and of the games, in English, Spanish, Japanese and a test language.
const char* gTextFiles[6] = {
    "FEENG.LOC", "IGENG.LOC", "IDL_SPANISH.LOC", "FEJPN.LOC", "IGJPN.LOC", "IDL_ESPERANTO.LOC",
};
// A text that was not found.
unsigned short gMissingText[128];

// Allocates the shared locale owner when it is first needed.
void InitializeDatabaseLocaleResources()
{
    if (!lbl_8061977C)
        lbl_8061977C = new ((cMemHeap*)0) DatabaseLocaleResources;
}

// Releases the shared locale owner.
void ShutdownDatabaseLocaleResources()
{
    if (lbl_8061977C) {
        delete lbl_8061977C;
        lbl_8061977C = 0;
    }
}

// Starts with the default locale index and empty buffers.
DatabaseLocaleResources::DatabaseLocaleResources()
    : mLocaleIndex(0), mPrimarySource(0), mSecondarySource(0)
{
}

// Releases both locale buffers.
DatabaseLocaleResources::~DatabaseLocaleResources()
{
    ReleaseSources(1, 1);
}

// Loads a text file into the first or the second buffer. A buffer in use stays as it is.
void DatabaseLocaleResources::LoadSource(int localeIndex, int primary)
{
    void** source = primary ? &mPrimarySource : &mSecondarySource;
    if (!*source) {
        mLocaleIndex = localeIndex;
        *source = LoadResource(gTextFiles[localeIndex], 0, 14, 0);
        LOCALE_create(*source, 1);
    }
}

// Releases the selected buffers independently.
void DatabaseLocaleResources::ReleaseSources(int releasePrimary, int releaseSecondary)
{
    if (mPrimarySource && releasePrimary) {
        MEM_free(mPrimarySource);
        mPrimarySource = 0;
    }
    if (mSecondarySource && releaseSecondary) {
        MEM_free(mSecondarySource);
        mSecondarySource = 0;
    }
}

// Finds a text by its number, in the first buffer that is loaded. A number without a text gives a
// blank one.
const unsigned short* DatabaseLocaleResources::GetText(int textId) const
{
    const void* source = mPrimarySource;
    if (!source)
        source = mSecondarySource;
    if (source) {
        const unsigned short* text = LOCALE_getstr(source, textId);
        if (!text) {
            char message[128];
            sprintf(message, " ");
            USTR_frombytes(gMissingText, (const unsigned char*)message);
            return gMissingText;
        }
        return text;
    }
    USTR_frombytes(gMissingText, (const unsigned char*)"File Not Loaded");
    return 0;
}

// Starts the descriptor with no allocated lookup table.
DatabaseTableDescriptor::DatabaseTableDescriptor() : mState(0)
{
}

// Releases the owned lookup table before the descriptor storage is destroyed.
DatabaseTableDescriptor::~DatabaseTableDescriptor()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
}

// Returns the first key absent from this descriptor and the optional exclusion table.
unsigned int DatabaseTableDescriptor::FindFreeKey(unsigned int firstKey, cHashTable* excluded)
{
    unsigned int key = firstKey;
    int index;
    while (HasKey(key) == true || (excluded && excluded->Find(index, key)))
        ++key;
    return key;
}

// Adds a missing key at the next active index when the lookup has room.
void DatabaseTableDescriptor::InsertKey(unsigned int key)
{
    if (HasKey(key) != true) {
        int row = mState->GetCount();
        if (row < mState->GetCapacity())
            mState->SetEntry(row, row, key);
    }
}

// Finds the first key whose selected payload equals the requested value.
extern "C" unsigned int FindDatabaseKeyByValue(cHashTable* const& hash, int value, int payload)
{
    int second;
    int first;
    const int* selected = &second;
    unsigned int count = hash->GetCount();
    unsigned int key = 0;
    if (payload == 0)
        selected = &first;
    for (unsigned int i = 0; i < count; ++i) {
        hash->GetValues(first, second, i);
        if (*selected == value) {
            key = hash->GetKeyAt(i);
            break;
        }
    }
    return key;
}

// Initializes the owned pointers before storage is created.
DatabasePayloadDescriptor::DatabasePayloadDescriptor()
{
    mIndex = 0;
    mSecondaryIndex = 0;
    mPayloadStore = 0;
}

// Releases the row stores and indexes before destroying the descriptor.
DatabasePayloadDescriptor::~DatabasePayloadDescriptor()
{
    ReleaseStorage();
}

// Clears backing rows before resetting the descriptor's active key range.
void DatabasePayloadDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mSecondaryIndex)
        mSecondaryIndex->ClearRows();
    if (mPayloadStore)
        mPayloadStore->ClearRows();
    mState->ResetCount();
}

// This descriptor leaves individual rows in place when cleared through this slot.
void DatabasePayloadDescriptor::ClearRow(unsigned int)
{
}

// Erases a found row from both indexes and removes its key.
int DatabasePayloadDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mSecondaryIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Creates the keyed payload stores on first use.
void DatabasePayloadDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(34, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 256);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabasePayloadRowIndex("org.dat", mState, 34);
    if (!mSecondaryIndex)
        mSecondaryIndex = new ((cMemHeap*)0) DatabaseSecondaryPayloadRowIndex("", mState, 34);
    if (!mPayloadStore)
        mPayloadStore = new ((cMemHeap*)0) DatabasePayloadStore(1);
}

// Releases each allocated payload store and clears its pointer.
void DatabasePayloadDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
    if (mSecondaryIndex) {
        delete mSecondaryIndex;
        mSecondaryIndex = 0;
    }
    if (mPayloadStore) {
        delete mPayloadStore;
        mPayloadStore = 0;
    }
}

// Clears current rows before loading the two indexes and their payload storage.
void DatabasePayloadDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    mSecondaryIndex->LoadFromText();
    mPayloadStore->LoadFromText();
}

// Transfers the hash, both indexes and payload rows.
void DatabasePayloadDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
    mSecondaryIndex->Transfer(cursor, transfer);
    mPayloadStore->Transfer(cursor, transfer);
}

// Initializes the owned pointers before storage is created.
DatabaseLookupDescriptor::DatabaseLookupDescriptor()
{
    mIndex = 0;
    mIndexedRows = 0;
    mTailIndex = 0;
    for (int i = 0; i < 2; ++i)
        mPairIndexes[i] = 0;
}

// Releases the row stores and indexes before destroying the descriptor.
DatabaseLookupDescriptor::~DatabaseLookupDescriptor()
{
    ReleaseStorage();
}

// Clears the parallel lookup rows before resetting the active key range.
void DatabaseLookupDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mIndexedRows)
        mIndexedRows->ResetStorage();
    for (int i = 0; i < 2; ++i)
        mPairIndexes[i]->ClearRows();
    if (mTailIndex)
        mTailIndex->ClearRows();
    mState->ResetCount();
}

// This descriptor leaves individual rows in place when cleared through this slot.
void DatabaseLookupDescriptor::ClearRow(unsigned int)
{
}

// Clears a matched lookup row and its indexed record, then removes its key.
int DatabaseLookupDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row != -1) {
        mIndex->ClearRow(row);
        for (int i = 0; i < 2; ++i)
            mPairIndexes[i]->ClearRow(row);
        ResetDatabaseIndexedRow(mIndexedRows->mRows + row, 0);
        mTailIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    } else {
        removed = 0;
    }
    return removed;
}

// Allocates missing members of the lookup descriptor.
void DatabaseLookupDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 126;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 455);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseLookupMainRowIndex("team.dat", mState, rowCapacity);
    if (!mIndexedRows)
        mIndexedRows = new ((cMemHeap*)0) DatabaseIndexedRowStore("roster.dat", mState, rowCapacity);
    if (!mPairIndexes[0])
        mPairIndexes[0] = new ((cMemHeap*)0) DatabaseLookupByteRowIndex("", mState, rowCapacity);
    if (!mPairIndexes[1])
        mPairIndexes[1] = new ((cMemHeap*)0) DatabaseLookupByteRowIndex("tstat.dat", mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseLookupTailRowIndex("", mState, rowCapacity);
}

// Releases the indexed store and all of its backing indexes.
void DatabaseLookupDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
    if (mIndexedRows) {
        delete mIndexedRows;
        mIndexedRows = 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (mPairIndexes[i]) {
            delete mPairIndexes[i];
            mPairIndexes[i] = 0;
        }
    }
    if (mTailIndex) {
        delete mTailIndex;
        mTailIndex = 0;
    }
}

// Clears the lookup descriptor before reloading each of its backing stores.
void DatabaseLookupDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    fn_8053BEC8(mIndexedRows);
    mPairIndexes[0]->LoadFromText();
    mPairIndexes[1]->LoadFromText();
    mTailIndex->LoadFromText();
}

// Swaps the paired lookup indexes and clears the rows in the new secondary slot.
void DatabaseLookupDescriptor::PrepareSecondaryRows()
{
    char savedName[16];
    cDatabaseIndex* primary = mPairIndexes[0];
    mPairIndexes[0] = mPairIndexes[1];
    mPairIndexes[1] = primary;
    mPairIndexes[0]->GetSourceName(savedName);
    mPairIndexes[1]->SetSourceName(savedName);
    mPairIndexes[0]->SetSourceName("");
    ClearSecondaryRows();
}

// Clears the second paired index without changing the other lookup stores.
void DatabaseLookupDescriptor::ClearSecondaryRows()
{
    mPairIndexes[1]->ClearRows();
}

// Transfers the lookup stores, passing the second paired index before the first.
void DatabaseLookupDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
    mIndexedRows->Transfer(cursor, transfer);
    mPairIndexes[1]->Transfer(cursor, transfer);
    mPairIndexes[0]->Transfer(cursor, transfer);
    mTailIndex->Transfer(cursor, transfer);
}

// Starts with no allocated rows and remembers the requested source and row capacity.
DatabaseTable0PrimaryDescriptor::DatabaseTable0PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity)
{
    mIndex = 0;
    strcpy(mSourceName, sourceName);
    mRowCapacity = rowCapacity;
}

// Frees the index and its lookup before the base descriptor is destroyed.
DatabaseTable0PrimaryDescriptor::~DatabaseTable0PrimaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 0.
void DatabaseTable0PrimaryDescriptor::ClearRows()
{
    ClearDatabaseDescriptorRows(mState, mIndex);
}

// Clears one row in table 0, using its fallback when needed.
void DatabaseTable0PrimaryDescriptor::ClearRow(unsigned int key)
{
    ClearDatabaseDescriptorRow(mIndex, key);
}

// Erases a key and its stored row in table 0.
int DatabaseTable0PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
}

// Allocates missing lookup and named row storage for the primary descriptor.
void DatabaseTable0PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 637);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseWideRowIndex(mSourceName, mState, mRowCapacity);
}

// Releases the hash table and row index for table 0.
void DatabaseTable0PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
}

// Loads the managers from their text file and marks each as one who came with the game.
void DatabaseTable0PrimaryDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    for (unsigned int row = 0; row < GetRowCount(); ++row)
        mIndex->WriteInt(MANAGER_LOADEDDB_NL, row, 1);
}

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable0PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Copies every row of another such table to the row of the same key.
void DatabaseTable0PrimaryDescriptor::ImportPrimaryRows(const DatabaseTable0PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseWideRowIndex* sourceIndex = static_cast<const DatabaseWideRowIndex*>(source->mIndex);
    for (unsigned int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        *((DatabaseWideRowIndex*)mIndex)->GetRow(FindFirstValue(key)) = *sourceIndex->GetRow(row);
    }
}

// Imports each secondary row into the primary record for its key.
void DatabaseTable0PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable0SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseCompactRowIndex* sourceIndex = source->mIndex;
    for (int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseCompactIndexRow* data = sourceIndex->GetRow(row);
        UnpackDatabaseTable0Row(&((DatabaseWideRowIndex*)mIndex)->mRows[destination], data);
    }
}

// Copies the managers who came with the game from another such table. Every one has a row here already.
void DatabaseTable0PrimaryDescriptor::ImportSelectedRows(const DatabaseTable0PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseWideRowIndex* sourceIndex = static_cast<DatabaseWideRowIndex*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(MANAGER_LOADEDDB_NL, row)) {
            int first;
            int destination;
            unsigned int key = sourceIndex->GetRowKey(row);
            mState->FindValues(first, destination, key);
            *((DatabaseWideRowIndex*)mIndex)->GetRow(destination) = *sourceIndex->GetRow(row);
        }
    }
}

// Captures capacity before table 0's backing stores are allocated.
DatabaseTable0SecondaryDescriptor::DatabaseTable0SecondaryDescriptor(unsigned int capacity)
{
    mIndex = 0;
    mRowCapacity = capacity;
}

// Releases the stores owned by table 0's secondary descriptor.
DatabaseTable0SecondaryDescriptor::~DatabaseTable0SecondaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 0's secondary descriptor.
void DatabaseTable0SecondaryDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mState)
        mState->ResetCount();
}

// Clears one row in table 0's secondary descriptor, using its fallback when needed.
void DatabaseTable0SecondaryDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
}

// Erases a key and its stored row in secondary table 0.
int DatabaseTable0SecondaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Allocates missing lookup and row storage for table 0’s secondary descriptor.
void DatabaseTable0SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 902);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseCompactRowIndex("", mState, mRowCapacity);
}

// Releases the hash table and row index for table 0's secondary descriptor.
void DatabaseTable0SecondaryDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
}

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable0SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable0SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable0PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseWideRowIndex* sourceIndex = static_cast<DatabaseWideRowIndex*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(MANAGER_LOADEDDB_NL, row) != 0)
            continue;
        unsigned int key = sourceIndex->GetRowKey(row);
        int first, second;
        mState->FindValues(first, second, key);
        const DatabaseWideRowIndex::Row* sourceRow = &sourceIndex->mRows[row];
        DatabaseCompactIndexRow* destination = mIndex->GetRow(second);
        PackDatabaseTable0Row(destination, sourceRow);
    }
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseCompactIndexRow* DatabaseTable0SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseCompactIndexRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Starts with no allocated rows and remembers the requested source and row capacity.
DatabaseTable1PrimaryDescriptor::DatabaseTable1PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity)
{
    mIndex = 0;
    strcpy(mSourceName, sourceName);
    mRowCapacity = rowCapacity;
}

// Frees the index and its lookup before the base descriptor is destroyed.
DatabaseTable1PrimaryDescriptor::~DatabaseTable1PrimaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 1.
void DatabaseTable1PrimaryDescriptor::ClearRows()
{
    ClearDatabaseDescriptorRows(mState, mIndex);
}

// Clears one row in table 1, using its fallback when needed.
void DatabaseTable1PrimaryDescriptor::ClearRow(unsigned int key)
{
    ClearDatabaseDescriptorRow(mIndex, key);
}

// Erases a key and its stored row in table 1.
int DatabaseTable1PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
}

// Allocates missing lookup and row storage for table 1's primary descriptor.
void DatabaseTable1PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1084);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable1Index(mSourceName, mState, mRowCapacity);
}

// Releases the hash table and row index for table 1.
void DatabaseTable1PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
}

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable1PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Expands each compact secondary row into the keyed primary storage.
void DatabaseTable1PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable1SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseTable1StorageIndex* sourceIndex = source->mIndex;
    for (int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseTable1StorageRow* data = sourceIndex->GetRow(row);
        fn_8052D9E0(&((DatabaseTable1Index*)mIndex)->mRows[destination], data);
    }
}

// Captures capacity before table 1's backing stores are allocated.
DatabaseTable1SecondaryDescriptor::DatabaseTable1SecondaryDescriptor(unsigned int capacity)
{
    mIndex = 0;
    mRowCapacity = capacity;
}

// Releases the stores owned by table 1's secondary descriptor.
DatabaseTable1SecondaryDescriptor::~DatabaseTable1SecondaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 1's secondary descriptor.
void DatabaseTable1SecondaryDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mState)
        mState->ResetCount();
}

// Clears one row in table 1's secondary descriptor, using its fallback when needed.
void DatabaseTable1SecondaryDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
}

// Erases a key and its stored row in secondary table 1.
int DatabaseTable1SecondaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Allocates missing lookup and row storage for table 1's secondary descriptor.
void DatabaseTable1SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1253);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable1StorageIndex("", mState, mRowCapacity);
}

// Releases the hash table and row index for table 1's secondary descriptor.
void DatabaseTable1SecondaryDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
}

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable1SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable1SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable1PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseTable1Index* sourceIndex = static_cast<DatabaseTable1Index*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(HITTINGCOACH_LOADEDDB_NL, row) != 0)
            continue;
        unsigned int key = sourceIndex->GetRowKey(row);
        int first, second;
        mState->FindValues(first, second, key);
        const DatabaseTable1Index::Row* sourceRow = &sourceIndex->mRows[row];
        DatabaseTable1StorageRow* destination = mIndex->GetRow(second);
        PackDatabaseTable1Row(destination, sourceRow);
    }
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable1StorageRow* DatabaseTable1SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable1StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Starts with no allocated rows and remembers the requested source and row capacity.
DatabaseTable2PrimaryDescriptor::DatabaseTable2PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity)
{
    mIndex = 0;
    strcpy(mSourceName, sourceName);
    mRowCapacity = rowCapacity;
}

// Frees the index and its lookup before the base descriptor is destroyed.
DatabaseTable2PrimaryDescriptor::~DatabaseTable2PrimaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 2.
void DatabaseTable2PrimaryDescriptor::ClearRows()
{
    ClearDatabaseDescriptorRows(mState, mIndex);
}

// Clears one row in table 2, using its fallback when needed.
void DatabaseTable2PrimaryDescriptor::ClearRow(unsigned int key)
{
    ClearDatabaseDescriptorRow(mIndex, key);
}

// Erases a key and its stored row in table 2.
int DatabaseTable2PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
}

// Allocates missing lookup and row storage for table 2's primary descriptor.
void DatabaseTable2PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1439);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable2Index(mSourceName, mState, mRowCapacity);
}

// Releases the hash table and row index for table 2.
void DatabaseTable2PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
}

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable2PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Expands each compact secondary row into the keyed primary storage.
void DatabaseTable2PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable2SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseTable2StorageIndex* sourceIndex = source->mIndex;
    for (int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseTable2StorageRow* data = sourceIndex->GetRow(row);
        fn_80530F0C(&((DatabaseTable2Index*)mIndex)->mRows[destination], data);
    }
}

// Captures capacity before table 2's backing stores are allocated.
DatabaseTable2SecondaryDescriptor::DatabaseTable2SecondaryDescriptor(unsigned int capacity)
{
    mIndex = 0;
    mRowCapacity = capacity;
}

// Releases the stores owned by table 2's secondary descriptor.
DatabaseTable2SecondaryDescriptor::~DatabaseTable2SecondaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 2's secondary descriptor.
void DatabaseTable2SecondaryDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mState)
        mState->ResetCount();
}

// Clears one row in table 2's secondary descriptor, using its fallback when needed.
void DatabaseTable2SecondaryDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
}

// Erases a key and its stored row in secondary table 2.
int DatabaseTable2SecondaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Allocates missing lookup and row storage for table 2's secondary descriptor.
void DatabaseTable2SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1608);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable2StorageIndex("", mState, mRowCapacity);
}

// Releases the hash table and row index for table 2's secondary descriptor.
void DatabaseTable2SecondaryDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
}

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable2SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable2SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable2PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseTable2Index* sourceIndex = static_cast<DatabaseTable2Index*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(PITCHINGCOACH_LOADEDDB_NL, row) != 0)
            continue;
        unsigned int key = sourceIndex->GetRowKey(row);
        int first, second;
        mState->FindValues(first, second, key);
        const DatabaseTable2Index::Row* sourceRow = &sourceIndex->mRows[row];
        DatabaseTable2StorageRow* destination = mIndex->GetRow(second);
        PackDatabaseTable2Row(destination, sourceRow);
    }
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable2StorageRow* DatabaseTable2SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable2StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Starts with no allocated rows and remembers the requested source and row capacity.
DatabaseTable3PrimaryDescriptor::DatabaseTable3PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity)
{
    mIndex = 0;
    strcpy(mSourceName, sourceName);
    mRowCapacity = rowCapacity;
}

// Frees the index and its lookup before the base descriptor is destroyed.
DatabaseTable3PrimaryDescriptor::~DatabaseTable3PrimaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 3.
void DatabaseTable3PrimaryDescriptor::ClearRows()
{
    ClearDatabaseDescriptorRows(mState, mIndex);
}

// Clears one row in table 3, using its fallback when needed.
void DatabaseTable3PrimaryDescriptor::ClearRow(unsigned int key)
{
    ClearDatabaseDescriptorRow(mIndex, key);
}

// Erases a key and its stored row in table 3.
int DatabaseTable3PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
}

// Allocates missing lookup and row storage for table 3's primary descriptor.
void DatabaseTable3PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1794);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable3Index(mSourceName, mState, mRowCapacity);
}

// Releases the hash table and row index for table 3.
void DatabaseTable3PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
}

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable3PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Expands each compact secondary row into the keyed primary storage.
void DatabaseTable3PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable3SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseTable3StorageIndex* sourceIndex = source->mIndex;
    for (int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseTable3StorageRow* data = sourceIndex->GetRow(row);
        fn_8053DB30(&((DatabaseTable3Index*)mIndex)->mRows[destination], data);
    }
}

// Captures capacity before table 3's backing stores are allocated.
DatabaseTable3SecondaryDescriptor::DatabaseTable3SecondaryDescriptor(unsigned int capacity)
{
    mIndex = 0;
    mRowCapacity = capacity;
}

// Releases the stores owned by table 3's secondary descriptor.
DatabaseTable3SecondaryDescriptor::~DatabaseTable3SecondaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 3's secondary descriptor.
void DatabaseTable3SecondaryDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mState)
        mState->ResetCount();
}

// Clears one row in table 3's secondary descriptor, using its fallback when needed.
void DatabaseTable3SecondaryDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
}

// Erases a key and its stored row in secondary table 3.
int DatabaseTable3SecondaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Allocates missing lookup and row storage for table 3's secondary descriptor.
void DatabaseTable3SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 1963);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable3StorageIndex("", mState, mRowCapacity);
}

// Releases the hash table and row index for table 3's secondary descriptor.
void DatabaseTable3SecondaryDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
}

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable3SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable3SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable3PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseTable3Index* sourceIndex = static_cast<DatabaseTable3Index*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(SCOUT_LOADEDDB_NL, row) != 0)
            continue;
        unsigned int key = sourceIndex->GetRowKey(row);
        int first, second;
        mState->FindValues(first, second, key);
        const DatabaseTable3Index::Row* sourceRow = &sourceIndex->mRows[row];
        DatabaseTable3StorageRow* destination = mIndex->GetRow(second);
        PackDatabaseTable3Row(destination, sourceRow);
    }
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable3StorageRow* DatabaseTable3SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable3StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Starts with no allocated rows and remembers the requested source and row capacity.
DatabaseTable4PrimaryDescriptor::DatabaseTable4PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity)
{
    mIndex = 0;
    strcpy(mSourceName, sourceName);
    mRowCapacity = rowCapacity;
}

// Frees the index and its lookup before the base descriptor is destroyed.
DatabaseTable4PrimaryDescriptor::~DatabaseTable4PrimaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 4.
void DatabaseTable4PrimaryDescriptor::ClearRows()
{
    ClearDatabaseDescriptorRows(mState, mIndex);
}

// Clears one row in table 4, using its fallback when needed.
void DatabaseTable4PrimaryDescriptor::ClearRow(unsigned int key)
{
    ClearDatabaseDescriptorRow(mIndex, key);
}

// Erases a key and its stored row in table 4.
int DatabaseTable4PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
}

// Allocates missing lookup and row storage for table 4's primary descriptor.
void DatabaseTable4PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 2149);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable4Index(mSourceName, mState, mRowCapacity);
}

// Releases the hash table and row index for table 4.
void DatabaseTable4PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
}

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable4PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Expands each compact secondary row into the keyed primary storage.
void DatabaseTable4PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable4SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseTable4StorageIndex* sourceIndex = source->mIndex;
    for (int row = 0; row < source->GetRowCount(); ++row) {
        unsigned int key = sourceIndex->GetRowKey(row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseTable4StorageRow* data = sourceIndex->GetRow(row);
        fn_805997C4(&((DatabaseTable4Index*)mIndex)->mRows[destination], data);
    }
}

// Captures capacity before table 4's backing stores are allocated.
DatabaseTable4SecondaryDescriptor::DatabaseTable4SecondaryDescriptor(unsigned int capacity)
{
    mIndex = 0;
    mRowCapacity = capacity;
}

// Releases the stores owned by table 4's secondary descriptor.
DatabaseTable4SecondaryDescriptor::~DatabaseTable4SecondaryDescriptor()
{
    ReleaseStorage();
}

// Clears allocated rows and resets the active count for table 4's secondary descriptor.
void DatabaseTable4SecondaryDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    if (mState)
        mState->ResetCount();
}

// Clears one row in table 4's secondary descriptor, using its fallback when needed.
void DatabaseTable4SecondaryDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
}

// Erases a key and its stored row in secondary table 4.
int DatabaseTable4SecondaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row == -1) {
        removed = 0;
    } else {
        mIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    }
    return removed;
}

// Allocates missing lookup and row storage for table 4's secondary descriptor.
void DatabaseTable4SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 2318);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable4StorageIndex("", mState, mRowCapacity);
}

// Releases the hash table and row index for table 4's secondary descriptor.
void DatabaseTable4SecondaryDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
}

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable4SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable4SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable4PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseTable4Index* sourceIndex = static_cast<DatabaseTable4Index*>(source->mIndex);
    for (int row = 0; row < source->GetRowCount(); ++row) {
        if (sourceIndex->ReadInt(TRAINER_LOADEDDB_NL, row) != 0)
            continue;
        unsigned int key = sourceIndex->GetRowKey(row);
        int first, second;
        mState->FindValues(first, second, key);
        const DatabaseTable4Index::Row* sourceRow = &sourceIndex->mRows[row];
        DatabaseTable4StorageRow* destination = mIndex->GetRow(second);
        PackDatabaseTable4Row(destination, sourceRow);
    }
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable4StorageRow* DatabaseTable4SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable4StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Starts with every auxiliary index pointer empty.
DatabaseAuxiliaryDescriptor::DatabaseAuxiliaryDescriptor()
{
    unsigned int i;
    mTailIndex = mIndex = 0;
    for (i = 0; i < 2; ++i)
        mSecondaryIndexes[i] = 0;
    for (i = 0; i < 2; ++i) {
        mGroups[i].mIndex = 0;
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j] = 0;
    }
    for (int k = 0; k < 5; ++k)
        mSlots[k] = 0;
}

// Releases the auxiliary indexes before the descriptor base is destroyed.
DatabaseAuxiliaryDescriptor::~DatabaseAuxiliaryDescriptor()
{
    ReleaseStorage();
}

// Clears the grouped auxiliary rows and resets the active key range.
void DatabaseAuxiliaryDescriptor::ClearRows()
{
    for (int i = 0; i < 2; ++i) {
        mGroups[i].mIndex->ClearRows();
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j]->ClearRows();
    }
    for (int i = 0; i < 5; ++i)
        mSlots[i]->ClearRows();
    mTailIndex->ClearRows();
    mState->ResetCount();
}

// Clears the key in each group, slot and tail index using its own fallback.
void DatabaseAuxiliaryDescriptor::ClearRow(unsigned int key)
{
    for (int i = 0; i < 2; ++i) {
        mGroups[i].mIndex->ClearRow(mGroups[i].mIndex->FindIndexOrDefault(key));
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j]->ClearRow(mGroups[i].mSubindexes[j]->FindIndexOrDefault(key));
    }
    for (int i = 0; i < 5; ++i)
        mSlots[i]->ClearRow(mSlots[i]->FindIndexOrDefault(key));
    mTailIndex->ClearRow(mTailIndex->FindIndexOrDefault(key));
}

// Clears a found row in every backing index before removing its key.
int DatabaseAuxiliaryDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row != -1) {
        mIndex->ClearRow(row);
        for (int i = 0; i < 2; ++i)
            mSecondaryIndexes[i]->ClearRow(row);
        for (int i = 0; i < 2; ++i) {
            mGroups[i].mIndex->ClearRow(row);
            for (int j = 0; j < 2; ++j)
                mGroups[i].mSubindexes[j]->ClearRow(row);
        }
        for (int i = 0; i < 5; ++i)
            mSlots[i]->ClearRow(row);
        mTailIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    } else {
        removed = 0;
    }
    return removed;
}

// Allocates each missing auxiliary store at the shared row capacity.
void DatabaseAuxiliaryDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 0xCB2;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 2573);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseExtendedMainRowIndex("attrib.dat", mState, rowCapacity);
    if (!mSecondaryIndexes[0])
        mSecondaryIndexes[0] = new ((cMemHeap*)0) DatabaseExtendedSideRowIndex("lhattrib.dat", mState, rowCapacity);
    if (!mSecondaryIndexes[1])
        mSecondaryIndexes[1] = new ((cMemHeap*)0) DatabaseExtendedSideRowIndex("rhattrib.dat", mState, rowCapacity);
    if (!mGroups[0].mIndex)
        mGroups[0].mIndex = new ((cMemHeap*)0) DatabaseExtendedByteRowIndex("", mState, rowCapacity);
    if (!mGroups[1].mIndex)
        mGroups[1].mIndex = new ((cMemHeap*)0) DatabaseExtendedByteRowIndex("bstats.dat", mState, rowCapacity);
    if (!mGroups[0].mSubindexes[0])
        mGroups[0].mSubindexes[0] = new ((cMemHeap*)0) DatabaseExtendedRow12Index("", mState, rowCapacity);
    if (!mGroups[0].mSubindexes[1])
        mGroups[0].mSubindexes[1] = new ((cMemHeap*)0) DatabaseExtendedRow12Index("", mState, rowCapacity);
    if (!mGroups[1].mSubindexes[0])
        mGroups[1].mSubindexes[0] = new ((cMemHeap*)0) DatabaseExtendedRow12Index("lhbstats.dat", mState, rowCapacity);
    if (!mGroups[1].mSubindexes[1])
        mGroups[1].mSubindexes[1] = new ((cMemHeap*)0) DatabaseExtendedRow12Index("rhbstats.dat", mState, rowCapacity);
    if (!mSlots[0])
        mSlots[0] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex("", mState, rowCapacity);
    if (!mSlots[1])
        mSlots[1] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex("fbstats.dat", mState, rowCapacity);
    if (!mSlots[2])
        mSlots[2] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex("mfbstats.dat", mState, rowCapacity);
    if (!mSlots[3])
        mSlots[3] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex("mfbstats.dat", mState, rowCapacity);
    if (!mSlots[4])
        mSlots[4] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex("mfbstats.dat", mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseAuxiliaryTailRow16Index("career.dat", mState, rowCapacity);
}

// Releases each allocated auxiliary store and clears its owning pointer.
void DatabaseAuxiliaryDescriptor::ReleaseStorage()
{
    unsigned int i = 0;
    if (mState != 0) {
        delete mState;
        mState = 0;
    }
    if (mIndex != 0) {
        delete mIndex;
        mIndex = 0;
    }
    for (i = 0; i < 2; ++i) {
        if (mSecondaryIndexes[i]) {
            delete mSecondaryIndexes[i];
            mSecondaryIndexes[i] = 0;
        }
    }
    for (i = 0; i < 2; ++i) {
        if (mGroups[i].mIndex) {
            delete mGroups[i].mIndex;
            mGroups[i].mIndex = 0;
        }
        for (int companion = 0; companion < 2; ++companion) {
            if (mGroups[i].mSubindexes[companion]) {
                delete mGroups[i].mSubindexes[companion];
                mGroups[i].mSubindexes[companion] = 0;
            }
        }
    }
    for (i = 0; i < 5; ++i) {
        if (mSlots[i]) {
            delete mSlots[i];
            mSlots[i] = 0;
        }
    }
    if (mTailIndex) {
        delete mTailIndex;
        mTailIndex = 0;
    }
}

// Loads the players from their text files and gives each full energy.
void DatabaseAuxiliaryDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    mSecondaryIndexes[0]->LoadFromText();
    mSecondaryIndexes[1]->LoadFromText();
    mGroups[1].mIndex->LoadFromText();
    mGroups[1].mSubindexes[1]->LoadFromText();
    mGroups[1].mSubindexes[0]->LoadFromText();
    mSlots[1]->LoadFromText();
    mTailIndex->LoadFromText();
    unsigned int rows = mState->GetCount();
    int energy = mIndex->GetFieldMaximum(PLAYERATTRIB_ENERGYLEVEL);
    for (unsigned int row = 0; row < rows; ++row) {
        mIndex->WriteInt(PLAYERATTRIB_ENERGYLEVEL, row, energy);
        mIndex->WriteInt(PLAYERATTRIB_PLAYEDTODAY, row, 0);
    }
}

// Moves source names to the secondary indexes after exchanging the groups and first two slots.
void DatabaseAuxiliaryDescriptor::PrepareSecondaryRows()
{
    DatabaseIndexGroup group = mGroups[0];
    char sourceName[16];
    mGroups[0] = mGroups[1];
    mGroups[1] = group;
    cDatabaseIndex* slot = mSlots[0];
    mSlots[0] = mSlots[1];
    mSlots[1] = slot;
    mGroups[0].mIndex->GetSourceName(sourceName);
    mGroups[1].mIndex->SetSourceName(sourceName);
    mGroups[0].mIndex->SetSourceName("");
    mGroups[0].mSubindexes[1]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[1]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[1]->SetSourceName("");
    mGroups[0].mSubindexes[0]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[0]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[0]->SetSourceName("");
    mSlots[0]->GetSourceName(sourceName);
    mSlots[1]->SetSourceName(sourceName);
    mSlots[0]->SetSourceName("");
    ClearSecondaryRows();
}

// Clears the secondary groups and slots while preserving the primary rows and keys.
void DatabaseAuxiliaryDescriptor::ClearSecondaryRows()
{
    for (int i = 1; i < 2; ++i) {
        mGroups[i].mIndex->ClearRows();
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j]->ClearRows();
    }
    for (int i = 1; i < 5; ++i)
        mSlots[i]->ClearRows();
}

// Transfers the associated stores in their original buffer order.
void DatabaseAuxiliaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
    for (int i = 0; i < 2; ++i)
        mSecondaryIndexes[i]->Transfer(cursor, transfer);
    for (int i = 0; i < 2; ++i) {
        mGroups[i].mIndex->Transfer(cursor, transfer);
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j]->Transfer(cursor, transfer);
    }
    for (int i = 0; i < 5; ++i)
        mSlots[i]->Transfer(cursor, transfer);
    mTailIndex->Transfer(cursor, transfer);
}

// Searches the auxiliary index with the shared reverse lookup.
extern "C" unsigned int FindAuxiliaryDatabaseKeyByValue(cHashTable* const& hash, int value, int payload)
{
    return FindDatabaseKeyByValue(hash, value, payload);
}

// Starts each owned index empty.
cDatabaseTableManager::ExtendedDescriptor::ExtendedDescriptor() : mIndex(0), mTailIndex(0)
{
    for (int i = 0; i < 2; ++i) {
        mGroups[i].mIndex = 0;
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j] = 0;
    }
}

// Releases the descriptor's stored indexes.
cDatabaseTableManager::ExtendedDescriptor::~ExtendedDescriptor()
{
    ReleaseStorage();
}

// Clears the extended rows while keeping the allocated indexes.
void cDatabaseTableManager::ExtendedDescriptor::ClearRows()
{
    if (mIndex)
        mIndex->ClearRows();
    for (int i = 0; i < 2; ++i) {
        if (mGroups[i].mIndex)
            mGroups[i].mIndex->ClearRows();
        for (int j = 0; j < 2; ++j) {
            if (mGroups[i].mSubindexes[j])
                mGroups[i].mSubindexes[j]->ClearRows();
        }
    }
    mTailIndex->ClearRows();
    mState->ResetCount();
}

// Clears each index's row for the key, using that index's fallback for a miss.
void cDatabaseTableManager::ExtendedDescriptor::ClearRow(unsigned int key)
{
    if (mIndex)
        mIndex->ClearRow(mIndex->FindIndexOrDefault(key));
    for (int i = 0; i < 2; ++i) {
        if (mGroups[i].mIndex)
            mGroups[i].mIndex->ClearRow(mGroups[i].mIndex->FindIndexOrDefault(key));
        for (int j = 0; j < 2; ++j) {
            if (mGroups[i].mSubindexes[j])
                mGroups[i].mSubindexes[j]->ClearRow(mGroups[i].mSubindexes[j]->FindIndexOrDefault(key));
        }
    }
    mTailIndex->ClearRow(mTailIndex->FindIndexOrDefault(key));
}

// Clears the shared row from all indexes before removing its key.
int cDatabaseTableManager::ExtendedDescriptor::EraseRow(unsigned int key)
{
    int row = mIndex->FindIndex(key);
    int removed;
    if (row != -1) {
        mIndex->ClearRow(row);
        for (int i = 0; i < 2; ++i) {
            mGroups[i].mIndex->ClearRow(row);
            for (int j = 0; j < 2; ++j)
                mGroups[i].mSubindexes[j]->ClearRow(row);
        }
        mTailIndex->ClearRow(row);
        mState->RemoveAt(row);
        removed = 1;
    } else {
        removed = 0;
    }
    return removed;
}

// Allocates each missing extended store at the shared row capacity.
void cDatabaseTableManager::ExtendedDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 1800;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, "/mvp2004/source/common/database/tablemanager.cpp", 2920);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryMainRowIndex("pitcher.dat", mState, rowCapacity);
    if (!mGroups[0].mIndex)
        mGroups[0].mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryPairRowIndex("", mState, rowCapacity);
    if (!mGroups[1].mIndex)
        mGroups[1].mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryPairRowIndex("pstats.dat", mState, rowCapacity);
    if (!mGroups[0].mSubindexes[1])
        mGroups[0].mSubindexes[1] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex("", mState, rowCapacity);
    if (!mGroups[0].mSubindexes[0])
        mGroups[0].mSubindexes[0] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex("", mState, rowCapacity);
    if (!mGroups[1].mSubindexes[1])
        mGroups[1].mSubindexes[1] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex("rhpstats.dat", mState, rowCapacity);
    if (!mGroups[1].mSubindexes[0])
        mGroups[1].mSubindexes[0] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex("lhpstats.dat", mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseAuxiliaryTailRowIndex("careerp.dat", mState, rowCapacity);
}

// Releases the extended descriptor’s hash table and all of its owned indexes.
void cDatabaseTableManager::ExtendedDescriptor::ReleaseStorage()
{
    if (mState) {
        delete mState;
        mState = 0;
    }
    if (mIndex) {
        delete mIndex;
        mIndex = 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (mGroups[i].mIndex) {
            delete mGroups[i].mIndex;
            mGroups[i].mIndex = 0;
        }
        for (int j = 0; j < 2; ++j) {
            if (mGroups[i].mSubindexes[j]) {
                delete mGroups[i].mSubindexes[j];
                mGroups[i].mSubindexes[j] = 0;
            }
        }
    }
    if (mTailIndex) {
        delete mTailIndex;
        mTailIndex = 0;
    }
}

// Loads the pitchers from their text files and gives each full stamina.
void cDatabaseTableManager::ExtendedDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    mGroups[1].mIndex->LoadFromText();
    mGroups[1].mSubindexes[1]->LoadFromText();
    mGroups[1].mSubindexes[0]->LoadFromText();
    mTailIndex->LoadFromText();
    unsigned int rows = mState->GetCount();
    for (unsigned int row = 0; row < rows; ++row) {
        int stamina = mIndex->ReadInt(PITCHATTRIB_STAMINA, row);
        mIndex->WriteInt(PITCHATTRIB_CURRENT_STAMINA_NL, row, stamina);
    }
}

// Moves source names to the secondary indexes after exchanging the two groups.
void cDatabaseTableManager::ExtendedDescriptor::PrepareSecondaryRows()
{
    DatabaseIndexGroup group = mGroups[0];
    char sourceName[16];
    mGroups[0] = mGroups[1];
    mGroups[1] = group;
    mGroups[0].mIndex->GetSourceName(sourceName);
    mGroups[1].mIndex->SetSourceName(sourceName);
    mGroups[0].mIndex->SetSourceName("");
    mGroups[0].mSubindexes[1]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[1]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[1]->SetSourceName("");
    mGroups[0].mSubindexes[0]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[0]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[0]->SetSourceName("");
    ClearSecondaryRows();
}

// Clears the secondary group while keeping the primary group intact.
void cDatabaseTableManager::ExtendedDescriptor::ClearSecondaryRows()
{
    for (int i = 1; i < 2; ++i) {
        mGroups[i].mIndex->ClearRows();
        mGroups[i].mSubindexes[1]->ClearRows();
        mGroups[i].mSubindexes[0]->ClearRows();
    }
}

// Transfers the hash and each index in descriptor order through the shared cursor.
void cDatabaseTableManager::ExtendedDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
    for (int i = 0; i < 2; ++i) {
        mGroups[i].mIndex->Transfer(cursor, transfer);
        for (int j = 0; j < 2; ++j)
            mGroups[i].mSubindexes[j]->Transfer(cursor, transfer);
    }
    mTailIndex->Transfer(cursor, transfer);
}

// Restores the record defaults and clears its inline byte array.
void DatabaseRecordBuffer::Reset()
{
    mKey = 0;
    mLevel = 4;
    mManagerID = 0;
    mInFirstPlace = 0;
    mInLastPlace = 0;
    mUnknown14 = 0;
    ClearBytes();
}

// Clears the inline byte array without touching the leading words.
void DatabaseRecordBuffer::ClearBytes()
{
    for (int i = 0; i < sizeof(mBytes); ++i)
        mBytes[i] = 0;
}

// Updates the lookup key and caches its classified category.
void DatabaseRecordBuffer::SetKey(unsigned int key)
{
    mKey = key;
    mLevel = lbl_8061930C->GetTeamLevel(key);
}

// Copies the six record words and the byte array, leaving the word at +0x18 alone.
DatabaseRecordBuffer& DatabaseRecordBuffer::CopyFrom(const DatabaseRecordBuffer& other)
{
    mKey = other.mKey;
    mLevel = other.mLevel;
    mManagerID = other.mManagerID;
    mInFirstPlace = other.mInFirstPlace;
    mInLastPlace = other.mInLastPlace;
    mUnknown14 = other.mUnknown14;
    MEM_copy(mBytes, other.mBytes, sizeof(mBytes));
    return *this;
}
