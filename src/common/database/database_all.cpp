// Comparison source for the database object. Member file boundaries are unresolved.
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databasepacking.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/namelist.h"
#include "common/deleteandclear.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/locale.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "common/calendar.h"
#include "unk/platformruntime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// The object starts with the scorekeeper.
#include "common/database/ingamedata/backend.cpp"

extern cHashTable* lbl_80619300;
extern unsigned int lbl_80619304;
extern "C" cHashTable* fn_8052AE7C(cHashTable* hash);
// The text files, in English, Spanish, Japanese and a test language, and the last text that was not found.
extern const char* lbl_80619764[];
extern unsigned short lbl_806877CC[];

// Borrows the row lookup and initializes the shared column dictionary on first use.
cDatabaseIndex::cDatabaseIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : mLookup(lookup),
      mFallbackKey(0),
      mChecksum(0),
      mRowCapacity(rowCount)
{
    strcpy(mSourceName, sourceName);
    if (!lbl_80619300) {
        cHashTable* storage = (cHashTable*)operator new(sizeof(cHashTable), (cMemHeap*)0);
        lbl_80619300 = fn_8052AE7C(storage);
    }
    ++lbl_80619304;
}

// Derived indexes own the backing rows. The base leaves the borrowed lookup intact.
cDatabaseIndex::~cDatabaseIndex()
{
}

// Clears every allocated row slot through the index's row implementation.
void cDatabaseIndex::ClearRows()
{
    for (unsigned int row = 0; row < GetRowCapacity(); ++row)
        ClearRow(row);
}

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

// Applies the selected field's normalization to the integer stored in the row.
extern "C" float ReadNormalizedDatabaseField(cDatabaseIndex* index, int field, unsigned int row)
{
    return NormalizeDatabaseFieldValue(index, field, index->ReadInt(field, row));
}

// Maps the field's integer range to the closed interval from zero to one.
extern "C" float NormalizeDatabaseFieldValue(cDatabaseIndex* index, int field, int value)
{
    const float maximum = index->GetFieldMaximum(field);
    const float minimum = index->GetFieldMinimum(field);
    float normalized = (static_cast<float>(value) - minimum) / (maximum - minimum);
    normalized = normalized > 1.0f ? 1.0f : normalized >= 0.0f ? normalized : 0.0f;
    return normalized;
}

extern "C" {
unsigned int FindDatabaseKeyByValue(cHashTable* const& hash, int value, int payload);
unsigned int FindAuxiliaryDatabaseKeyByValue(cHashTable* const& hash, int value, int payload);
}

// Finds the auxiliary key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindAuxiliaryKeyBySecondValue(int value) const
{
    return FindAuxiliaryDatabaseKeyByValue(mAuxiliaryTable.mState, value, 1);
}

// Finds the auxiliary key with the given first payload value, or zero.
unsigned int cDatabaseTableManager::FindAuxiliaryKeyByFirstValue(int value) const
{
    return FindAuxiliaryDatabaseKeyByValue(mAuxiliaryTable.mState, value, 0);
}

// Finds the extended key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindExtendedKeyBySecondValue(int value) const
{
    return FindDatabaseKeyByValue(mExtendedTable.mState, value, 1);
}

// Finds the lookup key with the given first payload value, or zero.
unsigned int cDatabaseTableManager::FindLookupKeyByFirstValue(int value) const
{
    return FindDatabaseKeyByValue(mKeyLookupTable.mState, value, 0);
}

// Finds the lookup key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindLookupKeyBySecondValue(int value) const
{
    return FindDatabaseKeyByValue(mKeyLookupTable.mState, value, 1);
}

// Reads a keyed float from an auxiliary group, with zero above the last group.
float cDatabaseTableManager::ReadAuxiliaryGroupFloatByKey(int field, unsigned int key, int group) const
{
    if (group <= 1) {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[group].mIndex;
        return index->ReadFloat(field, index->FindIndexOrDefault(key));
    }
    return 0.0f;
}

// Reads a keyed float from an auxiliary slot, with zero above the last slot.
float cDatabaseTableManager::ReadAuxiliarySlotFloatByKey(int field, unsigned int key, int slot) const
{
    if (slot <= 4) {
        cDatabaseIndex* index = mAuxiliaryTable.mSlots[slot];
        return index->ReadFloat(field, index->FindIndexOrDefault(key));
    }
    return 0.0f;
}

// Updates an integer in a selected auxiliary group.
void cDatabaseTableManager::WriteAuxiliaryGroupIntByKey(int field, unsigned int key, int group, int value)
{
    if (group <= 1) {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[group].mIndex;
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Updates an integer in one of the auxiliary group’s companion indexes.
void cDatabaseTableManager::WriteAuxiliaryGroupSubindexIntByKey(int field, unsigned int key, int group, int subindex, int value)
{
    if (subindex <= 1 && group <= 1) {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[group].mSubindexes[subindex];
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Reads an integer from one of the five auxiliary slots.
int cDatabaseTableManager::ReadAuxiliarySlotIntByKey(int field, unsigned int key, int slot) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mSlots[slot];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates an integer in a selected auxiliary slot.
void cDatabaseTableManager::WriteAuxiliarySlotIntByKey(int field, unsigned int key, int slot, int value)
{
    if (slot <= 4) {
        cDatabaseIndex* index = mAuxiliaryTable.mSlots[slot];
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Updates an integer in a selected extended group.
void cDatabaseTableManager::WriteExtendedGroupIntByKey(int field, unsigned int key, int group, int value)
{
    if (group <= 1) {
        cDatabaseIndex* index = mExtendedTable.mGroups[group].mIndex;
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Updates an integer in one of the extended group’s companion indexes.
void cDatabaseTableManager::WriteExtendedGroupSubindexIntByKey(int field, unsigned int key, int group, int subindex, int value)
{
    if (group <= 1 && subindex <= 1) {
        cDatabaseIndex* index = mExtendedTable.mGroups[group].mSubindexes[subindex];
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Reads an integer from one of the paired lookup indexes.
int cDatabaseTableManager::ReadLookupPairIntByKey(int field, unsigned int key, int second) const
{
    cDatabaseIndex* index = mKeyLookupTable.mPairIndexes[second ? 1 : 0];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates an integer in the selected lookup index.
void cDatabaseTableManager::WriteLookupPairIntByKey(int field, unsigned int key, int second, int value)
{
    cDatabaseIndex* index = mKeyLookupTable.mPairIndexes[second ? 1 : 0];
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads a float from one of the paired lookup indexes.
float cDatabaseTableManager::ReadLookupPairFloatByKey(int field, unsigned int key, int second) const
{
    cDatabaseIndex* index = mKeyLookupTable.mPairIndexes[second ? 1 : 0];
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes the supplied row of the selected auxiliary group.
void cDatabaseTableManager::WriteAuxiliaryGroupIntByRow(int field, unsigned int row, int group, int value)
{
    if (group <= 1)
        mAuxiliaryTable.mGroups[group].mIndex->WriteInt(field, row, value);
}

// Writes the supplied row in an auxiliary group’s companion index.
void cDatabaseTableManager::WriteAuxiliaryGroupSubindexIntByRow(int field, unsigned int row, int group, int subindex, int value)
{
    if (subindex <= 1 && group <= 1)
        mAuxiliaryTable.mGroups[group].mSubindexes[subindex]->WriteInt(field, row, value);
}

// Writes the supplied row of one of the five auxiliary slots.
void cDatabaseTableManager::WriteAuxiliarySlotIntByRow(int field, unsigned int row, int slot, int value)
{
    if (slot <= 4)
        mAuxiliaryTable.mSlots[slot]->WriteInt(field, row, value);
}

// Writes the supplied row of the selected extended group.
void cDatabaseTableManager::WriteExtendedGroupIntByRow(int field, unsigned int row, int group, int value)
{
    if (group <= 1)
        mExtendedTable.mGroups[group].mIndex->WriteInt(field, row, value);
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

// Provides the empty text-load hook for descriptors without a text source.
void DatabaseTableDescriptor::LoadFromText()
{
}

// Provides an empty preparation hook for descriptors without secondary indexes.
void DatabaseTableDescriptor::PrepareSecondaryRows()
{
}

// Provides an empty clear hook when the descriptor has no secondary rows.
void DatabaseTableDescriptor::ClearSecondaryRows()
{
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

// Reads the normalized auxiliary field for a key, using the fallback row on a miss.
float cDatabaseTableManager::GetAuxiliaryNormalizedFieldByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    return ReadNormalizedDatabaseField(index, field, index->FindIndexOrDefault(key));
}

// Reads the normalized auxiliary field at an existing row index.
float cDatabaseTableManager::GetAuxiliaryNormalizedFieldByRow(int field, unsigned int row) const
{
    return ReadNormalizedDatabaseField(mAuxiliaryTable.mIndex, field, row);
}

// Returns the auxiliary field's maximum.
int cDatabaseTableManager::GetAuxiliaryFieldMaximum(int field) const
{
    return mAuxiliaryTable.mIndex->GetFieldMaximum(field);
}

// Returns the auxiliary field's minimum.
int cDatabaseTableManager::GetAuxiliaryFieldMinimum(int field) const
{
    return mAuxiliaryTable.mIndex->GetFieldMinimum(field);
}

// Reads the normalized extended field for a key, using the fallback row on a miss.
float cDatabaseTableManager::GetExtendedNormalizedFieldByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mExtendedTable.mIndex;
    return ReadNormalizedDatabaseField(index, field, index->FindIndexOrDefault(key));
}

// Reads the normalized extended field at an existing row index.
float cDatabaseTableManager::GetExtendedNormalizedFieldByRow(int field, unsigned int row) const
{
    return ReadNormalizedDatabaseField(mExtendedTable.mIndex, field, row);
}

// Returns the extended field's maximum.
int cDatabaseTableManager::GetExtendedFieldMaximum(int field) const
{
    return mExtendedTable.mIndex->GetFieldMaximum(field);
}

// Returns the extended field's minimum.
int cDatabaseTableManager::GetExtendedFieldMinimum(int field) const
{
    return mExtendedTable.mIndex->GetFieldMinimum(field);
}

// Reads the auxiliary int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadAuxiliaryIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the auxiliary text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadAuxiliaryTextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the auxiliary int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteAuxiliaryIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads the auxiliary float field for the key, using its fallback on a miss.
float cDatabaseTableManager::ReadAuxiliaryFloatByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Reads the table 0 int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadTable0IntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mTable0.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the table 0 text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadTable0TextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mTable0.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the table 0 int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteTable0IntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mTable0.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Writes the table 0 int field for the supplied row.
void cDatabaseTableManager::WriteTable0IntByRow(int field, unsigned int row, int value)
{
    mTable0.mIndex->WriteInt(field, row, value);
}

// Reads the table 1 int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadTable1IntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mTable1.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the table 1 text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadTable1TextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mTable1.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the table 1 int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteTable1IntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mTable1.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Writes the table 1 int field for the supplied row.
void cDatabaseTableManager::WriteTable1IntByRow(int field, unsigned int row, int value)
{
    mTable1.mIndex->WriteInt(field, row, value);
}

// Reads the table 2 int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadTable2IntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mTable2.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the table 2 text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadTable2TextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mTable2.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the table 2 int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteTable2IntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mTable2.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Writes the table 2 int field for the supplied row.
void cDatabaseTableManager::WriteTable2IntByRow(int field, unsigned int row, int value)
{
    mTable2.mIndex->WriteInt(field, row, value);
}

// Reads the table 3 int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadTable3IntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mTable3.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the table 3 text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadTable3TextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mTable3.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the table 3 int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteTable3IntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mTable3.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Writes the table 3 int field for the supplied row.
void cDatabaseTableManager::WriteTable3IntByRow(int field, unsigned int row, int value)
{
    mTable3.mIndex->WriteInt(field, row, value);
}

// Reads the table 4 int field for the key, using its fallback on a miss.
int cDatabaseTableManager::ReadTable4IntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mTable4.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the table 4 text field for the key, using its fallback on a miss.
char* cDatabaseTableManager::ReadTable4TextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mTable4.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the table 4 int field for the key, using its fallback on a miss.
void cDatabaseTableManager::WriteTable4IntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mTable4.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Writes the table 4 int field for the supplied row.
void cDatabaseTableManager::WriteTable4IntByRow(int field, unsigned int row, int value)
{
    mTable4.mIndex->WriteInt(field, row, value);
}

// Reads a normalized field from the selected auxiliary index.
float cDatabaseTableManager::GetAuxiliarySecondaryNormalizedFieldByKey(int field, unsigned int key, int secondary) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mSecondaryIndexes[secondary];
    return ReadNormalizedDatabaseField(index, field, index->FindIndexOrDefault(key));
}

// Reads the selected auxiliary index with its fallback row on a missing key.
int cDatabaseTableManager::ReadAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mSecondaryIndexes[secondary];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates the selected auxiliary index with its fallback row on a missing key.
void cDatabaseTableManager::WriteAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary, int value)
{
    cDatabaseIndex* index = mAuxiliaryTable.mSecondaryIndexes[secondary];
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Returns the secondary auxiliary field's maximum.
int cDatabaseTableManager::GetAuxiliarySecondaryFieldMaximum(int field) const
{
    return mAuxiliaryTable.mSecondaryIndexes[1]->GetFieldMaximum(field);
}

// Returns the secondary auxiliary field's minimum.
int cDatabaseTableManager::GetAuxiliarySecondaryFieldMinimum(int field) const
{
    return mAuxiliaryTable.mSecondaryIndexes[1]->GetFieldMinimum(field);
}

// Decodes the auxiliary table's encoded text into the supplied wide-character buffer.
unsigned short* cDatabaseTableManager::ReadAuxiliaryWideTextByKey(int field, unsigned int key, unsigned short* output) const
{
    char text[1024];
    ReadAuxiliaryTextByKey(field, key, text);
    USTR_decodehex(output, reinterpret_cast<const unsigned char*>(text));
    return output;
}

// Writes the auxiliary text field for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteAuxiliaryTextByKey(int field, unsigned int key, const char* text)
{
    cDatabaseIndex* index = mAuxiliaryTable.mIndex;
    index->WriteText(field, index->FindIndexOrDefault(key), text, 0);
}

// Reads the auxiliary integer field at the supplied row index.
int cDatabaseTableManager::ReadAuxiliaryIntByRow(int field, unsigned int row) const
{
    return mAuxiliaryTable.mIndex->ReadInt(field, row);
}

// Reads the auxiliary text field at the supplied row index.
char* cDatabaseTableManager::ReadAuxiliaryTextByRow(int field, unsigned int row, char* output) const
{
    return mAuxiliaryTable.mIndex->ReadText(field, row, output);
}

// Writes the auxiliary integer field at the supplied row index.
void cDatabaseTableManager::WriteAuxiliaryIntByRow(int field, unsigned int row, int value)
{
    mAuxiliaryTable.mIndex->WriteInt(field, row, value);
}

// Reads the extended integer field for the key, using the fallback row on a miss.
int cDatabaseTableManager::ReadExtendedIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mExtendedTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the extended floating-point field for the key, using the fallback row on a miss.
float cDatabaseTableManager::ReadExtendedFloatByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mExtendedTable.mIndex;
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes the extended integer field for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteExtendedIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mExtendedTable.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads the extended integer field at the supplied row index.
int cDatabaseTableManager::ReadExtendedIntByRow(int field, unsigned int row) const
{
    return mExtendedTable.mIndex->ReadInt(field, row);
}

// Writes the extended integer field at the supplied row index.
void cDatabaseTableManager::WriteExtendedIntByRow(int field, unsigned int row, int value)
{
    mExtendedTable.mIndex->WriteInt(field, row, value);
}

// Reads an integer field in the last auxiliary index for the key, using the fallback row on a miss.
int cDatabaseTableManager::ReadAuxiliaryTailIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mTailIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads a floating-point field in the last auxiliary index for the key, using the fallback row on a miss.
float cDatabaseTableManager::ReadAuxiliaryTailFloatByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTable.mTailIndex;
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes an integer field in the last auxiliary index for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteAuxiliaryTailIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mAuxiliaryTable.mTailIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads an integer field in the last auxiliary index at the supplied row index.
int cDatabaseTableManager::ReadAuxiliaryTailIntByRow(int field, unsigned int row) const
{
    return mAuxiliaryTable.mTailIndex->ReadInt(field, row);
}

// Writes an integer field in the last auxiliary index at the supplied row index.
void cDatabaseTableManager::WriteAuxiliaryTailIntByRow(int field, unsigned int row, int value)
{
    mAuxiliaryTable.mTailIndex->WriteInt(field, row, value);
}

// Reads an integer field in the last extended index for the key, using the fallback row on a miss.
int cDatabaseTableManager::ReadExtendedTailIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mExtendedTable.mTailIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads a floating-point field in the last extended index for the key, using the fallback row on a miss.
float cDatabaseTableManager::ReadExtendedTailFloatByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mExtendedTable.mTailIndex;
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes an integer field in the last extended index for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteExtendedTailIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mExtendedTable.mTailIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads an integer field in the last extended index at the supplied row index.
int cDatabaseTableManager::ReadExtendedTailIntByRow(int field, unsigned int row) const
{
    return mExtendedTable.mTailIndex->ReadInt(field, row);
}

// Writes an integer field in the last extended index at the supplied row index.
void cDatabaseTableManager::WriteExtendedTailIntByRow(int field, unsigned int row, int value)
{
    mExtendedTable.mTailIndex->WriteInt(field, row, value);
}

// Reads the lookup integer field for the key, using the fallback row on a miss.
int cDatabaseTableManager::ReadLookupIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mKeyLookupTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the lookup text field for the key, using the fallback row on a miss.
char* cDatabaseTableManager::ReadLookupTextByKey(int field, unsigned int key, char* output) const
{
    cDatabaseIndex* index = mKeyLookupTable.mIndex;
    return index->ReadText(field, index->FindIndexOrDefault(key), output);
}

// Writes the lookup integer field for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteLookupIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mKeyLookupTable.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads the lookup text field at the supplied row index.
char* cDatabaseTableManager::ReadLookupTextByRow(int field, unsigned int row, char* output) const
{
    return mKeyLookupTable.mIndex->ReadText(field, row, output);
}

// Reads the manager integer field at the supplied row index.
int cDatabaseTableManager::ReadManagerIntByRow(int field, unsigned int row) const
{
    return mManagerTable.mIndex->ReadInt(field, row);
}

// Returns zero until the payload table has a hash state.
unsigned int cDatabaseTableManager::CountPayloadRows() const
{
    if (!mPayloadTable.GetLookup())
        return 0;
    return mPayloadTable.GetLookup()->GetCount();
}

// Reads a key from the selected auxiliary index by row.
unsigned int cDatabaseTableManager::GetAuxiliaryGroupRowKey(int row, int group) const
{
    return mAuxiliaryTable.mGroups[group].mIndex->GetRowKey(row);
}

// Reads a reference field for the resolved payload row.
int cDatabaseTableManager::ReadPayloadReferenceByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mPayloadTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads the payload value for the resolved row.
int cDatabaseTableManager::ReadPayloadValueByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mPayloadTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes the payload value for the resolved row.
void cDatabaseTableManager::WritePayloadValueByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mPayloadTable.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads a reference directly from a payload row.
int cDatabaseTableManager::ReadPayloadReferenceByRow(int field, unsigned int row) const
{
    return ((DatabasePayloadRowIndex*)mPayloadTable.mIndex)->ReadReference(field, row);
}

// Reads the value directly from a payload row.
int cDatabaseTableManager::ReadPayloadValueByRow(int field, unsigned int row) const
{
    return ((DatabasePayloadRowIndex*)mPayloadTable.mIndex)->ReadValue(field, row);
}

// Writes the value directly into a payload row.
void cDatabaseTableManager::WritePayloadValueByRow(int field, unsigned int row, int value)
{
    ((DatabasePayloadRowIndex*)mPayloadTable.mIndex)->WriteValue(field, row, value);
}

// Reads the key at the supplied row of the payload table.
unsigned int cDatabaseTableManager::GetPayloadRowKey(int row) const
{
    return mPayloadTable.mIndex->GetRowKey(row);
}

// Reads an integer field of the payload index using the fallback row on a miss.
int cDatabaseTableManager::ReadPayloadIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mPayloadTable.mIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes an integer field of the payload index using the fallback row on a miss.
void cDatabaseTableManager::WritePayloadIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mPayloadTable.mIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads an integer field of the secondary payload index using the fallback row on a miss.
int cDatabaseTableManager::ReadSecondaryPayloadIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mPayloadTable.mSecondaryIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes an integer field of the secondary payload index using the fallback row on a miss.
void cDatabaseTableManager::WriteSecondaryPayloadIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mPayloadTable.mSecondaryIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads an integer field of the payload index at the supplied row.
int cDatabaseTableManager::ReadPayloadIntByRow(int field, unsigned int row) const
{
    return mPayloadTable.mIndex->ReadInt(field, row);
}

// Writes an integer field of the payload index at the supplied row.
void cDatabaseTableManager::WritePayloadIntByRow(int field, unsigned int row, int value)
{
    mPayloadTable.mIndex->WriteInt(field, row, value);
}

// Reads the word selected by row and field.
unsigned int cDatabaseTableManager::ReadPayloadRowWord(int forwarded, unsigned int row,
                                                       unsigned char field) const
{
    return ReadDatabasePayloadRowWord(mPayloadTable.mPayloadStore, forwarded, row, field);
}

// Writes the word selected by row and field.
void cDatabaseTableManager::WritePayloadRowWord(int forwarded, unsigned int row, unsigned char field,
                                                unsigned int value)
{
    WriteDatabasePayloadRowWord(mPayloadTable.mPayloadStore, forwarded, row, field, value);
}

// Returns the high flag from the packed payload status word.
unsigned int cDatabaseTableManager::GetPayloadHighFlag(int forwarded) const
{
    return GetDatabasePayloadHighFlag(mPayloadTable.mPayloadStore, forwarded);
}

// Sets the high flag from the supplied nonzero test.
void cDatabaseTableManager::SetPayloadHighFlag(int forwarded, int enabled)
{
    SetDatabasePayloadHighFlag(mPayloadTable.mPayloadStore, forwarded, enabled);
}

// Reads the active entry count from the packed payload status word.
unsigned int cDatabaseTableManager::CountPayloadEntries(int forwarded) const
{
    return CountDatabasePayloadEntries(mPayloadTable.mPayloadStore, forwarded);
}

// Reads the first stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntryFirstWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFirstWord(mPayloadTable.mPayloadStore, forwarded, entry);
}

// Reads the second stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntrySecondWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntrySecondWord(mPayloadTable.mPayloadStore, forwarded, entry);
}

// Reads the third stored word as a signed value.
int cDatabaseTableManager::GetPayloadEntryThirdWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryThirdWord(mPayloadTable.mPayloadStore, forwarded, entry);
}

// Reads the fourth stored word as a signed value.
int cDatabaseTableManager::GetPayloadEntryFourthWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFourthWord(mPayloadTable.mPayloadStore, forwarded, entry);
}

// Reads the fifth stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntryFifthWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFifthWord(mPayloadTable.mPayloadStore, forwarded, entry);
}

// Resets the entry count and reinitializes the entry fields.
void cDatabaseTableManager::ResetPayloadEntries(int forwarded)
{
    ResetDatabasePayloadEntries(mPayloadTable.mPayloadStore, forwarded);
}

// Appends an entry while the payload has spare capacity.
void cDatabaseTableManager::AppendPayloadEntry(int forwarded, unsigned int first, unsigned int second,
                                               int third, unsigned int fifth, int fourth)
{
    AppendDatabasePayloadEntry(mPayloadTable.mPayloadStore, forwarded, first, second, third, fifth, fourth);
}

// Reads an integer field of the lookup tail index using the fallback row on a miss.
int cDatabaseTableManager::ReadLookupTailIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mKeyLookupTable.mTailIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes an integer field of the lookup tail index using the fallback row on a miss.
void cDatabaseTableManager::WriteLookupTailIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mKeyLookupTable.mTailIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Hashes the string assembled by the qualified table-key caller.
unsigned int HashQualifiedTableKey(const char* text, int length)
{
    return HashString(text, length);
}

extern const char lbl_805B3CE0[];

// Uses the same namespace separator as the database's stored keys.
extern "C" unsigned int HashScopedTableKey(const char* key, const char* scope)
{
    char qualified[128] = "";
    strcpy(qualified, scope);
    strcat(qualified, lbl_805B3CE0);
    strcat(qualified, key);
    return HashQualifiedTableKey(qualified, 0);
}

// Hashes the caller-provided table key.
unsigned int HashTableKey(const char* text, int length)
{
    return HashString(text, length);
}

// Hashes a complete, NUL-terminated table key.
unsigned int HashTableKey(const char* text)
{
    return HashTableKey(text, 0);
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
    if (!mTable0.GetLookup())
        return 0;
    return mTable0.GetLookup()->GetCount();
}

// The manager table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountManagerRows() const
{
    if (!mManagerTable.GetLookup())
        return 0;
    return mManagerTable.GetLookup()->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable1Rows() const
{
    if (!mTable1.GetLookup())
        return 0;
    return mTable1.GetLookup()->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable2Rows() const
{
    if (!mTable2.GetLookup())
        return 0;
    return mTable2.GetLookup()->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable3Rows() const
{
    if (!mTable3.GetLookup())
        return 0;
    return mTable3.GetLookup()->GetCount();
}

// The selected table has no rows before its state exists.
unsigned int cDatabaseTableManager::CountTable4Rows() const
{
    if (!mTable4.GetLookup())
        return 0;
    return mTable4.GetLookup()->GetCount();
}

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


// Selects an available key and copies the record into table 0's storage.
unsigned int cDatabaseTableManager::InsertTable0StorageRow(unsigned int firstKey, const DatabaseCompactIndexRow* row)
{
    unsigned int key = mTable0Storage.DatabaseTableDescriptor::FindFreeKey(firstKey, mManagerTable.mState);
    mTable0Storage.InsertRow(key, *row);
    return key;
}

// Selects an available key and copies the record into table 1's storage.
unsigned int cDatabaseTableManager::InsertTable1StorageRow(unsigned int firstKey, const void* row)
{
    unsigned int key = mTable1Storage.DatabaseTableDescriptor::FindFreeKey(firstKey, 0);
    mTable1Storage.InsertRow(key, *(const DatabaseTable1StorageRow*)row);
    return key;
}

// Selects an available key and copies the record into table 2's storage.
unsigned int cDatabaseTableManager::InsertTable2StorageRow(unsigned int firstKey, const void* row)
{
    unsigned int key = mTable2Storage.DatabaseTableDescriptor::FindFreeKey(firstKey, 0);
    mTable2Storage.InsertRow(key, *(const DatabaseTable2StorageRow*)row);
    return key;
}

// Selects an available key and copies the record into table 3's storage.
unsigned int cDatabaseTableManager::InsertTable3StorageRow(unsigned int firstKey, const void* row)
{
    unsigned int key = mTable3Storage.DatabaseTableDescriptor::FindFreeKey(firstKey, 0);
    mTable3Storage.InsertRow(key, *(const DatabaseTable3StorageRow*)row);
    return key;
}

// Selects an available key and copies the record into table 4's storage.
unsigned int cDatabaseTableManager::InsertTable4StorageRow(unsigned int firstKey, const void* row)
{
    unsigned int key = mTable4Storage.DatabaseTableDescriptor::FindFreeKey(firstKey, 0);
    mTable4Storage.InsertRow(key, *(const DatabaseTable4StorageRow*)row);
    return key;
}

// Each descriptor looks up row keys in its own index, independent of the other tables.
unsigned int cDatabaseTableManager::GetTable0RowKey(int row) const
{
    return mTable0.mIndex->GetRowKey(row);
}

unsigned int cDatabaseTableManager::GetManagerRowKey(int row) const
{
    return mManagerTable.mIndex->GetRowKey(row);
}

unsigned int cDatabaseTableManager::GetTable1RowKey(int row) const
{
    return mTable1.mIndex->GetRowKey(row);
}

unsigned int cDatabaseTableManager::GetTable2RowKey(int row) const
{
    return mTable2.mIndex->GetRowKey(row);
}

unsigned int cDatabaseTableManager::GetTable3RowKey(int row) const
{
    return mTable3.mIndex->GetRowKey(row);
}

unsigned int cDatabaseTableManager::GetTable4RowKey(int row) const
{
    return mTable4.mIndex->GetRowKey(row);
}

// Reads the row count from the second descriptor for table 0.
unsigned int cDatabaseTableManager::CountTable0SecondaryRows() const
{
    if (!mTable0Storage.GetLookup())
        return 0;
    return mTable0Storage.GetLookup()->GetCount();
}

// Reads the row count from the second descriptor for table 1.
unsigned int cDatabaseTableManager::CountTable1SecondaryRows() const
{
    if (!mTable1Storage.GetLookup())
        return 0;
    return mTable1Storage.GetLookup()->GetCount();
}

// Reads the row count from the second descriptor for table 2.
unsigned int cDatabaseTableManager::CountTable2SecondaryRows() const
{
    if (!mTable2Storage.GetLookup())
        return 0;
    return mTable2Storage.GetLookup()->GetCount();
}

// Reads the row count from the second descriptor for table 3.
unsigned int cDatabaseTableManager::CountTable3SecondaryRows() const
{
    if (!mTable3Storage.GetLookup())
        return 0;
    return mTable3Storage.GetLookup()->GetCount();
}

// Reads the row count from the second descriptor for table 4.
unsigned int cDatabaseTableManager::CountTable4SecondaryRows() const
{
    if (!mTable4Storage.GetLookup())
        return 0;
    return mTable4Storage.GetLookup()->GetCount();
}

// An unloaded auxiliary table has zero rows.
unsigned int cDatabaseTableManager::CountAuxiliaryTableRows() const
{
    if (!mAuxiliaryTable.GetLookup())
        return 0;
    return mAuxiliaryTable.GetLookup()->GetCount();
}

// An unloaded extended table has zero rows.
unsigned int cDatabaseTableManager::CountExtendedTableRows() const
{
    if (!mExtendedTable.GetLookup())
        return 0;
    return mExtendedTable.GetLookup()->GetCount();
}

// Checks whether the key is present in the auxiliary table.
bool cDatabaseTableManager::HasAuxiliaryKey(unsigned int key) const
{
    int index;
    if (mAuxiliaryTable.GetLookup()->Find(index, key))
        return true;
    return false;
}

// Checks whether the key is present in the extended table.
bool cDatabaseTableManager::HasExtendedKey(unsigned int key) const
{
    int index;
    if (mExtendedTable.GetLookup()->Find(index, key))
        return true;
    return false;
}

class DatabaseNodeTree;

// The manager allocates this owner for the tree and its shared attachment pool.
class DatabaseNodeTreeOwner
{
public:
    DatabaseNodeTreeOwner();
    virtual ~DatabaseNodeTreeOwner();
    int ReadAttachmentKind1(int key, int attachmentKey, int relatedKey, DatabaseTreeAttachmentPayload& output);
    int ReadAttachmentKind2(int key, int attachmentKey, int relatedKey, DatabaseTreeAttachmentPayload& output);
    void WriteAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    template <int kind>
    int SumAttachments(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int SumAttachmentKind1(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int SumAttachmentKind2(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int CollectSortedAttachmentKeys(int key, unsigned short* output);
    int CollectRelatedKeys(int nodeKey, int attachmentKey, unsigned int* output);
    int CollectFilteredRelatedKeys(int nodeKey, int attachmentKey, int filter, unsigned int* output);
    void LoadTreeArchive();
    void EraseNode(int key);
    void ResetTree();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    DatabaseNodeTree* mTree;
};

// Normalizes the selected field in an auxiliary secondary row.
float cDatabaseTableManager::GetAuxiliarySecondaryNormalizedFieldByRow(int field, unsigned int row, int secondary) const
{
    return ReadNormalizedDatabaseField(mAuxiliaryTable.mSecondaryIndexes[secondary], field, row);
}

// Reads an integer field in the selected auxiliary secondary table.
int cDatabaseTableManager::ReadAuxiliarySecondaryIntByRow(int field, unsigned int row, int secondary) const
{
    return mAuxiliaryTable.mSecondaryIndexes[secondary]->ReadInt(field, row);
}

// Whether a player is on one of the two disabled lists of a team.
int cDatabaseTableManager::IsDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID) const
{
    unsigned int index = 0;
    unsigned int count = CountDisabledPlayers(teamID, list);
    for (; index < count; ++index) {
        if (GetDisabledPlayer(teamID, list, index) == playerID)
            return 1;
    }
    return 0;
}

// Routes the packed attachment to its tree store with a 16-bit attachment key.
void cDatabaseTableManager::MergeTreeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                                         const DatabaseTreeAttachmentPayload& payload)
{
    mNodeTreeOwner->MergeAttachmentKind1(key, (unsigned short)attachmentKey, relatedKey, payload);
}

// Routes the packed attachment to its tree store with a 16-bit attachment key.
void cDatabaseTableManager::MergeTreeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                         const DatabaseTreeAttachmentPayload& payload)
{
    mNodeTreeOwner->MergeAttachmentKind2(key, (unsigned short)attachmentKey, relatedKey, payload);
}

// The extended table uses its configured fallback when the key is missing.
int cDatabaseTableManager::FindExtendedRowOrDefault(unsigned int key) const
{
    return mExtendedTable.mIndex->FindIndexOrDefault(key);
}

extern "C" void fn_8059AC80(DatabaseStoredRow* row, unsigned short* text, unsigned int capacity);
extern "C" void fn_8059BD58(DatabaseStoredRow* row, unsigned int amount);

// The record copier may refresh a fallback label before filling the caller's buffer.
void cDatabaseTableManager::CopyRowLabel(unsigned int row, unsigned short* text,
                                          unsigned int capacity) const
{
    fn_8059AC80(mRows->GetRow(row), text, capacity);
}

// Lets the record writer determine the label length from its terminator.
void cDatabaseTableManager::SetRowLabel(unsigned int row, const unsigned short* text)
{
    WriteDatabaseStoredRowLabel(mRows->GetRow(row), text, 0);
}

// Missing row indices have no record.
DatabaseStoredRow* cDatabaseTableManager::GetRow(unsigned int row) const
{
    return mRows->GetRow(row);
}

// Forwards the scalar field and its replacement value to the record writer.
void cDatabaseTableManager::SetRowWord(unsigned int row, int field, unsigned int value)
{
    WriteDatabaseStoredLabelWord(mRows->GetRow(row), field, value);
}

// Returns the numeric column selected by the record reader.
unsigned int cDatabaseTableManager::GetRowColumn(unsigned int row, int field) const
{
    return fn_8059B988(mRows->GetRow(row), field);
}

// Reads the separate word field through its selector.
unsigned int cDatabaseTableManager::GetRowWord(unsigned int row, int field) const
{
    return ReadDatabaseStoredLabelWord(mRows->GetRow(row), field);
}

// Forwards the column and supplied value to the existing update operation.
void cDatabaseTableManager::UpdateRowColumn(unsigned int row, int field, unsigned int value)
{
    AccumulateDatabaseStoredColumn(mRows->GetRow(row), field, value);
}

// Passes the same increment to the record's paired counter update.
void cDatabaseTableManager::AccumulateRowCounters(unsigned int row, unsigned int amount)
{
    fn_8059BD58(mRows->GetRow(row), amount);
}

// Returns the existing status operation's result for the selected row.
int cDatabaseTableManager::SetRowStatusFlag(unsigned int row, int field)
{
    return SetDatabaseStoredRowStatusFlag(mRows->GetRow(row), field);
}

extern const char lbl_805B3B4C[];
extern const char lbl_805B3C54[];
extern const char lbl_805B40B8[];

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseWideRowIndex::DatabaseWideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 48-byte backing rows before the base destructor runs.
DatabaseWideRowIndex::~DatabaseWideRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears one full-width record if its slot is allocated.
void DatabaseWideRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseCompactRowIndex::DatabaseCompactRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseCompactIndexRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 8-byte backing rows before the base destructor runs.
DatabaseCompactRowIndex::~DatabaseCompactRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears one compact record if its slot is allocated.
void DatabaseCompactRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// The maximum hook supplies the default zero bound.
int DatabaseCompactRowIndex::GetFieldMaximum(int)
{
    return 0;
}

// The minimum hook supplies the default zero bound.
int DatabaseCompactRowIndex::GetFieldMinimum(int)
{
    return 0;
}

// The compact integer read hook supplies zero.
int DatabaseCompactRowIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Preserves the caller’s text buffer for an unsupported typed read.
char* DatabaseCompactRowIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// The compact integer write hook leaves the record intact.
void DatabaseCompactRowIndex::WriteInt(int, unsigned int, int)
{
}

// Returns a writable record for an already selected array index.
DatabaseCompactIndexRow* DatabaseCompactRowIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns a read-only record for an already selected array index.
const DatabaseCompactIndexRow* DatabaseCompactRowIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Replaces the stored row with the supplied eight-byte record.
DatabaseCompactIndexRow& DatabaseCompactIndexRow::CopyFrom(const DatabaseCompactIndexRow& other)
{
    MEM_copy(this, &other, sizeof(*this));
    return *this;
}

extern const char lbl_805B4BAC[];

// Allocates and clears the backing rows and initializes the scoped fallback key.
DatabaseAuxiliaryMainRowIndex::DatabaseAuxiliaryMainRowIndex(const char* sourceName, cHashTable* lookup,
                                                           unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B4BAC);
}

// Releases the backing rows before destroying the common index.
DatabaseAuxiliaryMainRowIndex::~DatabaseAuxiliaryMainRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseAuxiliaryMainRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryTailRowIndex::DatabaseAuxiliaryTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 12-byte backing rows before the base destructor runs.
DatabaseAuxiliaryTailRowIndex::~DatabaseAuxiliaryTailRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseAuxiliaryTailRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryPairRowIndex::DatabaseAuxiliaryPairRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 12-byte backing rows before the base destructor runs.
DatabaseAuxiliaryPairRowIndex::~DatabaseAuxiliaryPairRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseAuxiliaryPairRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryGroupRowIndex::DatabaseAuxiliaryGroupRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 12-byte backing rows before the base destructor runs.
DatabaseAuxiliaryGroupRowIndex::~DatabaseAuxiliaryGroupRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseAuxiliaryGroupRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates and clears the backing rows and initializes the scoped fallback key.
DatabaseExtendedMainRowIndex::DatabaseExtendedMainRowIndex(const char* sourceName, cHashTable* lookup,
                                                         unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the backing rows before destroying the common index.
DatabaseExtendedMainRowIndex::~DatabaseExtendedMainRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseExtendedMainRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedSideRowIndex::DatabaseExtendedSideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 16-byte backing rows before the base destructor runs.
DatabaseExtendedSideRowIndex::~DatabaseExtendedSideRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseExtendedSideRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates zeroed rows and keeps the base fallback key.
DatabaseRow28Index::DatabaseRow28Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
}

// Releases the owned 28-byte backing rows before the base destructor runs.
DatabaseRow28Index::~DatabaseRow28Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears an allocated row without changing the index.
void DatabaseRow28Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Supplies the native zero default for the maximum field bound.
int DatabaseRow28Index::GetFieldMaximum(int)
{
    return 0;
}

// Supplies the native zero default for the minimum field bound.
int DatabaseRow28Index::GetFieldMinimum(int)
{
    return 0;
}

// Reads the stored word or flag and returns zero for an unsupported field or row.
int DatabaseRow28Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            value = mRows[row].mWord;
            break;
        case 1:
            value = mRows[row].mFlag;
            break;
        }
    }
    return value;
}

// Copies one of the two supported text fields from an allocated row.
char* DatabaseRow28Index::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Stores a bounded string, measuring its length only when the caller passes zero.
void DatabaseRow28Index::WriteText(int field, unsigned int row, const char* source, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length == 0)
        length = strlen(source);
    switch (field) {
    case 0: {
        int count = length;
        if (count > 10)
            count = 10;
        strncpy(mRows[row].mFirstText, source, count);
        mRows[row].mFirstText[count] = 0;
        break;
    }
    case 1: {
        int count = length;
        if (count > 13)
            count = 13;
        strncpy(mRows[row].mSecondText, source, count);
        mRows[row].mSecondText[count] = 0;
        break;
    }
    }
}

// Returns the empty default text in the caller’s output buffer.
char* DatabaseExtendedSideRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// The extended side index supplies a no-op text write hook.
void DatabaseExtendedSideRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Returns 100 for the bounded fields, with zero as the default upper bound.
int DatabaseWideRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case MANAGER_BIRTHDAY:
        value = 0;
        break;
    case MANAGER_AUDIOID:
        value = 0;
        break;
    case MANAGER_STANDARD_NL:
        value = 0;
        break;
    case MANAGER_HEIGHT:
        value = 0;
        break;
    case MANAGER_WEIGHT:
        value = 0;
        break;
    case MANAGER_JERSEYNUM:
        value = 0;
        break;
    case MANAGER_FACE:
        value = 0;
        break;
    case MANAGER_FACE2004STYLE:
        value = 0;
        break;
    case MANAGER_BONEPROFILE:
        value = 0;
        break;
    case MANAGER_SKINTONE:
        value = 0;
        break;
    case MANAGER_BODYTYPE:
        value = 0;
        break;
    case MANAGER_HAIRSTYLE:
        value = 0;
        break;
    case MANAGER_HAIRCOLOUR:
        value = 0;
        break;
    case MANAGER_FACIALHAIR:
        value = 0;
        break;
    case MANAGER_REALLIFE:
        value = 0;
        break;
    case MANAGER_SALARY:
        value = 0;
        break;
    case MANAGER_CONTRACTLEN:
        value = 0;
        break;
    case MANAGER_LOADEDDB_NL:
        value = 0;
        break;
    case MANAGER_HITTING:
        value = 100;
        break;
    case MANAGER_BASERUNNING:
        value = 100;
        break;
    case MANAGER_FIELDING:
        value = 100;
        break;
    case MANAGER_PITCHING:
        value = 100;
        break;
    }
    return value;
}

// Returns the zero lower bound used by the wide index.
int DatabaseWideRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case MANAGER_BIRTHDAY:
        value = 0;
        break;
    case MANAGER_AUDIOID:
        value = 0;
        break;
    case MANAGER_STANDARD_NL:
        value = 0;
        break;
    case MANAGER_HEIGHT:
        value = 0;
        break;
    case MANAGER_WEIGHT:
        value = 0;
        break;
    case MANAGER_JERSEYNUM:
        value = 0;
        break;
    case MANAGER_FACE:
        value = 0;
        break;
    case MANAGER_FACE2004STYLE:
        value = 0;
        break;
    case MANAGER_BONEPROFILE:
        value = 0;
        break;
    case MANAGER_SKINTONE:
        value = 0;
        break;
    case MANAGER_BODYTYPE:
        value = 0;
        break;
    case MANAGER_HAIRSTYLE:
        value = 0;
        break;
    case MANAGER_HAIRCOLOUR:
        value = 0;
        break;
    case MANAGER_FACIALHAIR:
        value = 0;
        break;
    case MANAGER_REALLIFE:
        value = 0;
        break;
    case MANAGER_SALARY:
        value = 0;
        break;
    case MANAGER_CONTRACTLEN:
        value = 0;
        break;
    case MANAGER_LOADEDDB_NL:
        value = 0;
        break;
    case MANAGER_HITTING:
        value = 0;
        break;
    case MANAGER_BASERUNNING:
        value = 0;
        break;
    case MANAGER_FIELDING:
        value = 0;
        break;
    case MANAGER_PITCHING:
        value = 0;
        break;
    }
    return value;
}

// Reads an unsigned packed field, returning zero for a missing row or selector.
int DatabaseWideRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case MANAGER_BIRTHDAY:
            value = mRows[row].mBirthday;
            break;
        case MANAGER_AUDIOID:
            value = mRows[row].mAudioID;
            break;
        case MANAGER_STANDARD_NL:
            value = mRows[row].mStandard;
            break;
        case MANAGER_HEIGHT:
            value = mRows[row].mHeight;
            break;
        case MANAGER_WEIGHT:
            value = mRows[row].mWeight;
            break;
        case MANAGER_JERSEYNUM:
            value = mRows[row].mJerseyNumber;
            break;
        case MANAGER_FACE:
            value = mRows[row].mFace;
            break;
        case MANAGER_FACE2004STYLE:
            value = mRows[row].mFace2004Style;
            break;
        case MANAGER_BONEPROFILE:
            value = mRows[row].mBoneProfile;
            break;
        case MANAGER_SKINTONE:
            value = mRows[row].mSkinTone;
            break;
        case MANAGER_BODYTYPE:
            value = mRows[row].mBodyType;
            break;
        case MANAGER_HAIRSTYLE:
            value = mRows[row].mHairStyle;
            break;
        case MANAGER_HAIRCOLOUR:
            value = mRows[row].mHairColour;
            break;
        case MANAGER_FACIALHAIR:
            value = mRows[row].mFacialHair;
            break;
        case MANAGER_REALLIFE:
            value = mRows[row].mRealLife;
            break;
        case MANAGER_SALARY:
            value = mRows[row].mSalary;
            break;
        case MANAGER_CONTRACTLEN:
            value = mRows[row].mContractLength;
            break;
        case MANAGER_LOADEDDB_NL:
            value = mRows[row].mLoadedDB;
            break;
        case MANAGER_HITTING:
            value = mRows[row].mHitting;
            break;
        case MANAGER_BASERUNNING:
            value = mRows[row].mBaserunning;
            break;
        case MANAGER_FIELDING:
            value = mRows[row].mFielding;
            break;
        case MANAGER_PITCHING:
            value = mRows[row].mPitching;
            break;
        }
    }
    return value;
}

// Copies either stored string for a valid row.
char* DatabaseWideRowIndex::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

typedef float (DatabaseWideRowIndex::*WideRowFloatReader)(unsigned int row);
extern const WideRowFloatReader lbl_805B6B60[6];

// Selects the native conversion for a numeric field.
float DatabaseWideRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6B60[field])(row);
    return value;
}

// Clamps a numeric field before writing its packed bits.
void DatabaseWideRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case MANAGER_BIRTHDAY:
        mRows[row].mBirthday = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case MANAGER_AUDIOID:
        mRows[row].mAudioID = value > 32767 ? 32767 : value < 0 ? 0 : value;
        break;
    case MANAGER_STANDARD_NL:
        mRows[row].mStandard = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case MANAGER_HEIGHT:
        mRows[row].mHeight = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case MANAGER_WEIGHT:
        mRows[row].mWeight = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case MANAGER_JERSEYNUM:
        mRows[row].mJerseyNumber = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case MANAGER_FACE:
        mRows[row].mFace = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case MANAGER_FACE2004STYLE:
        mRows[row].mFace2004Style = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case MANAGER_BONEPROFILE:
        mRows[row].mBoneProfile = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case MANAGER_SKINTONE:
        mRows[row].mSkinTone = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case MANAGER_BODYTYPE:
        mRows[row].mBodyType = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case MANAGER_HAIRSTYLE:
        mRows[row].mHairStyle = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case MANAGER_HAIRCOLOUR:
        mRows[row].mHairColour = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case MANAGER_FACIALHAIR:
        mRows[row].mFacialHair = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case MANAGER_REALLIFE:
        mRows[row].mRealLife = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case MANAGER_SALARY:
        mRows[row].mSalary = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case MANAGER_CONTRACTLEN:
        mRows[row].mContractLength = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case MANAGER_LOADEDDB_NL:
        mRows[row].mLoadedDB = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case MANAGER_HITTING:
        mRows[row].mHitting = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case MANAGER_BASERUNNING:
        mRows[row].mBaserunning = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case MANAGER_FIELDING:
        mRows[row].mFielding = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case MANAGER_PITCHING:
        mRows[row].mPitching = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    }
}

extern const int lbl_805B6B90[2];

// Limits the stored string to its field capacity and writes the terminator.
void DatabaseWideRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;

    if (length <= 0)
        length = strlen(text);
    int limit = lbl_805B6B90[field] - 1;
    if (length > limit)
        length = limit;

    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = 0;
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = 0;
        break;
    }
}

// Restores the stored field's numeric offset before converting it to float.
float DatabaseWideRowIndex::ReadField3WithOffset(unsigned int row)
{
    float value = ReadInt(MANAGER_HEIGHT, row) + 48;
    return value;
}

// Restores the stored field's numeric offset before converting it to float.
float DatabaseWideRowIndex::ReadField4WithOffset(unsigned int row)
{
    float value = ReadInt(MANAGER_WEIGHT, row) + 100;
    return value;
}

// Converts the first stored column to the calendar month for the float reader.
float DatabaseWideRowIndex::ReadDateMonth(unsigned int row)
{
    int birthday = ReadInt(MANAGER_BIRTHDAY, row);
    return GetDayDate(birthday).month;
}

// Converts the first stored column to the calendar year for the float reader.
float DatabaseWideRowIndex::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(MANAGER_BIRTHDAY, row));
    return date.year;
}

// Converts the first stored column to the calendar day for the float reader.
float DatabaseWideRowIndex::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(MANAGER_BIRTHDAY, row));
    return date.day;
}

// What the manager is paid, in dollars.
float DatabaseWideRowIndex::ReadSalary(unsigned int row)
{
    int level = ReadInt(MANAGER_SALARY, row);
    float salary = lbl_8061930C->GetStaffSalary(level);
    return salary;
}

// This row format supplies the default for floating-point columns.
float DatabaseCompactRowIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// This row format supplies the default for floating-point columns.
float DatabaseExtendedSideRowIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// The compact index has no writable text field.
void DatabaseCompactRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Gives the upper bound for each integer field, with zero for unrecognized selectors.
int DatabaseAuxiliaryMainRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 100;
        break;
    case 1:
        value = 15;
        break;
    case 2:
        value = 15;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 100;
        break;
    case 5:
        value = 101;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 15;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 100;
        break;
    case 10:
        value = 100;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 15;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 100;
        break;
    case 15:
        value = 100;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 15;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 100;
        break;
    case 20:
        value = 100;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 15;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 100;
        break;
    case 25:
        value = 100;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 100;
        break;
    }
    return value;
}

// Returns the zero lower bound for the auxiliary main fields.
int DatabaseAuxiliaryMainRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    }
    return value;
}

// Reads the requested packed field, with zero as the missing-row or field default.
int DatabaseAuxiliaryMainRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        case 14:
            value = mRows[row].mField14;
            break;
        case 15:
            value = mRows[row].mField15;
            break;
        case 16:
            value = mRows[row].mField16;
            break;
        case 17:
            value = mRows[row].mField17;
            break;
        case 18:
            value = mRows[row].mField18;
            break;
        case 19:
            value = mRows[row].mField19;
            break;
        case 20:
            value = mRows[row].mField20;
            break;
        case 21:
            value = mRows[row].mField21;
            break;
        case 22:
            value = mRows[row].mField22;
            break;
        case 23:
            value = mRows[row].mField23;
            break;
        case 24:
            value = mRows[row].mField24;
            break;
        case 25:
            value = mRows[row].mField25;
            break;
        case 26:
            value = mRows[row].mField26;
            break;
        case 27:
            value = mRows[row].mField27;
            break;
        }
    }
    return value;
}

// Clamps the value to the selected packed field before writing an allocated row.
void DatabaseAuxiliaryMainRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 15:
        mRows[row].mField15 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 16:
        mRows[row].mField16 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 17:
        mRows[row].mField17 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 18:
        mRows[row].mField18 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 19:
        mRows[row].mField19 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 20:
        mRows[row].mField20 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 21:
        mRows[row].mField21 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 22:
        mRows[row].mField22 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 23:
        mRows[row].mField23 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 24:
        mRows[row].mField24 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 25:
        mRows[row].mField25 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 26:
        mRows[row].mField26 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 27:
        mRows[row].mField27 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    }
}

// Only field eight has a nonzero upper bound.
int DatabaseAuxiliaryTailRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 2;
        break;
    }
    return value;
}

// Returns the zero lower bound for the auxiliary tail fields.
int DatabaseAuxiliaryTailRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    }
    return value;
}

// Reads a packed field from an allocated tail row.
int DatabaseAuxiliaryTailRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        }
    }
    return value;
}

// Stores a field in the tail row, limited to the field’s representable range.
void DatabaseAuxiliaryTailRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 2047 ? 2047 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 4095 ? 4095 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 511 ? 511 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 4095 ? 4095 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 8191 ? 8191 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 8191 ? 8191 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    }
}

// Returns the defined upper bound for an auxiliary pair column, or zero by default.
int DatabaseAuxiliaryPairRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 2;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    }
    return value;
}

// Returns the zero lower bound for the auxiliary pair fields.
int DatabaseAuxiliaryPairRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    }
    return value;
}

// Reads a packed field from an allocated pair row.
int DatabaseAuxiliaryPairRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        }
    }
    return value;
}

extern float (DatabaseAuxiliaryPairRowIndex::*const lbl_805B6BD8[])(unsigned int);

// Evaluates a floating-point column for the selected row.
float DatabaseAuxiliaryPairRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6BD8[field])(row);
    return value;
}

// Adds one third of integer column 2 to column 1.
float DatabaseAuxiliaryPairRowIndex::AccumulateWeightedIntegerColumns12(unsigned int row)
{
    float result = ReadInt(1, row);
    result += ReadInt(2, row) * (1.0f / 3.0f);
    return result;
}

// Returns nine times integer column 6 divided by the weighted total, with zero for a nonpositive total.
float DatabaseAuxiliaryPairRowIndex::ReadScaledColumn6Rate(unsigned int row)
{
    float value = ReadInt(6, row);
    float weight = AccumulateWeightedIntegerColumns12(row);
    float rate = 0.0f;
    if (weight > 0.0f)
        rate = (value * 9.0f) / weight;
    return rate;
}

// Returns integer column 3 as a fraction of its sum with column 4, with zero for a nonpositive total.
float DatabaseAuxiliaryPairRowIndex::ReadIntegerColumn3Share(unsigned int row)
{
    float first = ReadInt(3, row);
    float total = first + (float)ReadInt(4, row);
    float ratio = 0.0f;
    if (total > 0.0f)
        ratio = first / total;
    return ratio;
}

// Returns the zero default for floating-point column 3.
float DatabaseAuxiliaryPairRowIndex::ReadFloatColumn3(unsigned int)
{
    return 0.0f;
}

// Adds integer columns 7 and 8 as floating-point values.
float DatabaseAuxiliaryPairRowIndex::SumIntegerColumns78(unsigned int row)
{
    int first = ReadInt(7, row);
    int second = ReadInt(8, row);
    float total = (float)first + (float)second;
    return total;
}

// Returns the zero default for floating-point column 5.
float DatabaseAuxiliaryPairRowIndex::ReadFloatColumn5(unsigned int)
{
    return 0.0f;
}

// Returns the zero default for floating-point column 6.
float DatabaseAuxiliaryPairRowIndex::ReadFloatColumn6(unsigned int)
{
    return 0.0f;
}

// Returns the zero default for floating-point column 7.
float DatabaseAuxiliaryPairRowIndex::ReadFloatColumn7(unsigned int)
{
    return 0.0f;
}

// Limits the value to the field width before writing an allocated pair row.
void DatabaseAuxiliaryPairRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 511 ? 511 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    }
}

// The auxiliary group queries report a zero upper bound.
int DatabaseAuxiliaryGroupRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    }
    return value;
}

// The auxiliary group queries report a zero lower bound.
int DatabaseAuxiliaryGroupRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    }
    return value;
}

// Reads the requested integer field from an allocated group row.
int DatabaseAuxiliaryGroupRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        }
    }
    return value;
}

// Stores a bounded value in the selected group field.
void DatabaseAuxiliaryGroupRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 511 ? 511 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 31 ? 31 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 31 ? 31 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    }
}

// Gives the upper bound for each integer field, with zero for unrecognized selectors.
int DatabaseExtendedMainRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 15;
        break;
    case 13:
        value = 100;
        break;
    case 14:
        value = 15;
        break;
    case 15:
        value = 15;
        break;
    case 16:
        value = 15;
        break;
    case 17:
        value = 15;
        break;
    case 18:
        value = 15;
        break;
    case 19:
        value = 15;
        break;
    case 20:
        value = 15;
        break;
    case 21:
        value = 15;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 255;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    case 28:
        value = 0;
        break;
    case 29:
        value = 100;
        break;
    case 30:
        value = 0;
        break;
    case 31:
        value = 0;
        break;
    case 32:
        value = 0;
        break;
    case 33:
        value = 0;
        break;
    case 34:
        value = 0;
        break;
    case 35:
        value = 0;
        break;
    case 36:
        value = 0;
        break;
    case 37:
        value = 0;
        break;
    case 38:
        value = 0;
        break;
    case 39:
        value = 0;
        break;
    case 40:
        value = 0;
        break;
    case 41:
        value = 0;
        break;
    case 42:
        value = 0;
        break;
    case 43:
        value = 0;
        break;
    case 44:
        value = 0;
        break;
    case 45:
        value = 0;
        break;
    case 46:
        value = 0;
        break;
    case 47:
        value = 0;
        break;
    case 48:
        value = 0;
        break;
    case 49:
        value = 0;
        break;
    case 50:
        value = 0;
        break;
    case 51:
        value = 0;
        break;
    case 52:
        value = 0;
        break;
    case 53:
        value = 0;
        break;
    case 54:
        value = 0;
        break;
    }
    return value;
}

// Returns the zero lower bound for the extended main fields.
int DatabaseExtendedMainRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    case 28:
        value = 0;
        break;
    case 29:
        value = 0;
        break;
    case 30:
        value = 0;
        break;
    case 31:
        value = 0;
        break;
    case 32:
        value = 0;
        break;
    case 33:
        value = 0;
        break;
    case 34:
        value = 0;
        break;
    case 35:
        value = 0;
        break;
    case 36:
        value = 0;
        break;
    case 37:
        value = 0;
        break;
    case 38:
        value = 0;
        break;
    case 39:
        value = 0;
        break;
    case 40:
        value = 0;
        break;
    case 41:
        value = 0;
        break;
    case 42:
        value = 0;
        break;
    case 43:
        value = 0;
        break;
    case 44:
        value = 0;
        break;
    case 45:
        value = 0;
        break;
    case 46:
        value = 0;
        break;
    case 47:
        value = 0;
        break;
    case 48:
        value = 0;
        break;
    case 49:
        value = 0;
        break;
    case 50:
        value = 0;
        break;
    case 51:
        value = 0;
        break;
    case 52:
        value = 0;
        break;
    case 53:
        value = 0;
        break;
    case 54:
        value = 0;
        break;
    }
    return value;
}

// Reads an allocated row's selected unsigned integer field.
int DatabaseExtendedMainRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        case 14:
            value = mRows[row].mField14;
            break;
        case 15:
            value = mRows[row].mField15;
            break;
        case 16:
            value = mRows[row].mField16;
            break;
        case 17:
            value = mRows[row].mField17;
            break;
        case 18:
            value = mRows[row].mField18;
            break;
        case 19:
            value = mRows[row].mField19;
            break;
        case 20:
            value = mRows[row].mField20;
            break;
        case 21:
            value = mRows[row].mField21;
            break;
        case 22:
            value = mRows[row].mField22;
            break;
        case 23:
            value = mRows[row].mField23;
            break;
        case 24:
            value = mRows[row].mField24;
            break;
        case 25:
            value = mRows[row].mField25;
            break;
        case 26:
            value = mRows[row].mField26;
            break;
        case 27:
            value = mRows[row].mField27;
            break;
        case 28:
            value = mRows[row].mField28;
            break;
        case 29:
            value = mRows[row].mField29;
            break;
        case 30:
            value = mRows[row].mField30;
            break;
        case 31:
            value = mRows[row].mField31;
            break;
        case 32:
            value = mRows[row].mField32;
            break;
        case 33:
            value = mRows[row].mField33;
            break;
        case 34:
            value = mRows[row].mField34;
            break;
        case 35:
            value = mRows[row].mField35;
            break;
        case 36:
            value = mRows[row].mField36;
            break;
        case 37:
            value = mRows[row].mField37;
            break;
        case 38:
            value = mRows[row].mField38;
            break;
        case 39:
            value = mRows[row].mField39;
            break;
        case 40:
            value = mRows[row].mField40;
            break;
        case 41:
            value = mRows[row].mField41;
            break;
        case 42:
            value = mRows[row].mField42;
            break;
        case 43:
            value = mRows[row].mField43;
            break;
        case 44:
            value = mRows[row].mField44;
            break;
        case 45:
            value = mRows[row].mField45;
            break;
        case 46:
            value = mRows[row].mField46;
            break;
        case 47:
            value = mRows[row].mField47;
            break;
        case 48:
            value = mRows[row].mField48;
            break;
        case 49:
            value = mRows[row].mField49;
            break;
        case 50:
            value = mRows[row].mField50;
            break;
        case 51:
            value = mRows[row].mField51;
            break;
        case 52:
            value = mRows[row].mField52;
            break;
        case 53:
            value = mRows[row].mField53;
            break;
        case 54:
            value = mRows[row].mField54;
            break;
        }
    }
    return value;
}

// Keeps the signed input within the field's supported interval before storing it.
void DatabaseExtendedMainRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 31 ? 31 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 15:
        mRows[row].mField15 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 16:
        mRows[row].mField16 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 17:
        mRows[row].mField17 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 18:
        mRows[row].mField18 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 19:
        mRows[row].mField19 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 20:
        mRows[row].mField20 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 21:
        mRows[row].mField21 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 22:
        mRows[row].mField22 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 23:
        mRows[row].mField23 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 24:
        mRows[row].mField24 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 25:
        mRows[row].mField25 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 26:
        mRows[row].mField26 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 27:
        mRows[row].mField27 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 28:
        mRows[row].mField28 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 29:
        mRows[row].mField29 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 30:
        mRows[row].mField30 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 31:
        mRows[row].mField31 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 32:
        mRows[row].mField32 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 33:
        mRows[row].mField33 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 34:
        mRows[row].mField34 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 35:
        mRows[row].mField35 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 36:
        mRows[row].mField36 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 37:
        mRows[row].mField37 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 38:
        mRows[row].mField38 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 39:
        mRows[row].mField39 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 40:
        mRows[row].mField40 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 41:
        mRows[row].mField41 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 42:
        mRows[row].mField42 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 43:
        mRows[row].mField43 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 44:
        mRows[row].mField44 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case 45:
        mRows[row].mField45 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 46:
        mRows[row].mField46 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 47:
        mRows[row].mField47 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 48:
        mRows[row].mField48 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 49:
        mRows[row].mField49 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 50:
        mRows[row].mField50 = value > 31 ? 31 : value < 0 ? 0 : value;
        break;
    case 51:
        mRows[row].mField51 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 52:
        mRows[row].mField52 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 53:
        mRows[row].mField53 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 54:
        mRows[row].mField54 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    }
}

// Copies either stored text field if the row and field are present.
char* DatabaseExtendedMainRowIndex::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch (field) {
        case 0:
            strcpy(output, mRows[row].mFirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mSecondText);
            break;
        }
    }
    return output;
}

// Field must be 0 or 1. Leave room for the selected field's terminator.
void DatabaseExtendedMainRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;

    if (length <= 0)
        length = strlen(text);
    int limit = lbl_805B6B90[field] - 1;
    if (length > limit)
        length = limit;

    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = 0;
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = 0;
        break;
    }
}

// Restores the numeric offset after converting the stored field to float.
float DatabaseExtendedMainRowIndex::ReadField2WithOffset(unsigned int row)
{
    float value = (float)ReadInt(2, row) + 48.0f;
    return value;
}

// Restores the numeric offset after converting the stored field to float.
float DatabaseExtendedMainRowIndex::ReadField3WithOffset(unsigned int row)
{
    float value = (float)ReadInt(3, row) + 100.0f;
    return value;
}

// Gives the upper bound for each integer field, with zero for unrecognized selectors.
int DatabaseExtendedSideRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 100;
        break;
    case 1:
        value = 100;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    }
    return value;
}

// Returns the zero lower bound for the extended side fields.
int DatabaseExtendedSideRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    }
    return value;
}

// Reads the selected packed field from an allocated side row.
int DatabaseExtendedSideRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        case 14:
            value = mRows[row].mField14;
            break;
        case 15:
            value = mRows[row].mField15;
            break;
        case 16:
            value = mRows[row].mField16;
            break;
        case 17:
            value = mRows[row].mField17;
            break;
        case 18:
            value = mRows[row].mField18;
            break;
        case 19:
            value = mRows[row].mField19;
            break;
        case 20:
            value = mRows[row].mField20;
            break;
        case 21:
            value = mRows[row].mField21;
            break;
        case 22:
            value = mRows[row].mField22;
            break;
        case 23:
            value = mRows[row].mField23;
            break;
        case 24:
            value = mRows[row].mField24;
            break;
        case 25:
            value = mRows[row].mField25;
            break;
        case 26:
            value = mRows[row].mField26;
            break;
        }
    }
    return value;
}

// Clamps the input to the field’s range before storing it in a side row.
void DatabaseExtendedSideRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 15:
        mRows[row].mField15 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 16:
        mRows[row].mField16 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 17:
        mRows[row].mField17 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 18:
        mRows[row].mField18 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 19:
        mRows[row].mField19 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 20:
        mRows[row].mField20 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 21:
        mRows[row].mField21 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 22:
        mRows[row].mField22 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 23:
        mRows[row].mField23 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 24:
        mRows[row].mField24 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 25:
        mRows[row].mField25 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 26:
        mRows[row].mField26 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    }
}

// Writes the stored halfword or flag without changing the other fields.
void DatabaseRow28Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;

    switch ((unsigned int)field) {
    case 0:
        mRows[row].mWord = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mFlag = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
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

// Searches the auxiliary index with the shared reverse lookup.
extern "C" unsigned int FindAuxiliaryDatabaseKeyByValue(cHashTable* const& hash, int value, int payload)
{
    return FindDatabaseKeyByValue(hash, value, payload);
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

// Updates the lookup key and caches its classified category.
void DatabaseRecordBuffer::SetKey(unsigned int key)
{
    mKey = key;
    mLevel = lbl_8061930C->GetTeamLevel(key);
}

// Clears the inline byte array without touching the leading words.
void DatabaseRecordBuffer::ClearBytes()
{
    for (int i = 0; i < sizeof(mBytes); ++i)
        mBytes[i] = 0;
}

// Supplies the default empty text for an index with numeric columns only.
char* DatabaseLookupTailRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Updates one of the two halfword columns within its unsigned range.
void DatabaseLookupTailRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    }
}

// This index has no writable text columns.
void DatabaseLookupTailRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Updates the selected byte or packed column without changing its neighboring fields.
void DatabaseExtendedByteRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    }
}

// Saturates the input to the selected column width before updating the extended row.
void DatabaseExtendedRow12Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    }
}

// Saturates the input to the selected column width before updating the auxiliary tail row.
void DatabaseAuxiliaryTailRow16Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 4095 ? 4095 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 16383 ? 16383 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 8191 ? 8191 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 4095 ? 4095 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 4095 ? 4095 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 2047 ? 2047 : value < 0 ? 0 : value;
        break;
    }
}

// Saturates the input to the selected column width before updating the packed row.
void DatabaseExtendedPackedRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 2047 ? 2047 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    }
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

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable0PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// The names that made-up people get, while they are in memory.
cNameList* gNameList = 0;

// Reads the names from the disc.
void OpenNameList()
{
    if (!gNameList)
        gNameList = new ((cMemHeap*)0x100) cNameList;
    gNameList->Load("names.csv");
}

// Frees them again.
void CloseNameList()
{
    DELETE_AND_CLEAR(gNameList);
}

// Whether the names are in memory.
int IsNameListOpen()
{
    return gNameList != 0;
}

// Picks a first and a last name by two numbers of any size. The same numbers always give the same name.
void PickName(char* firstName, int firstSize, int firstNumber, char* lastName, int lastSize, int lastNumber)
{
    if (IsNameListOpen() == 1)
        gNameList->CopyName(firstName, firstSize, firstNumber % gNameList->GetCount(), lastName, lastSize,
                            lastNumber % gNameList->GetCount());
}

// Turns a number from 0 to 127 into a rating from 36 to 99, for a manager who is made up.
int ScaleStaffRating(int number)
{
    const float range = 64.0f;
    float rating = number * (range / 128.0f);
    return (int)(rating + (100.0f - range));
}

// Makes up a manager from a compact row: the date of birth, the looks, the pay and the ratings all come
// from the same two numbers, so a row always gives the same person. A height is kept less 48 inches and
// a weight less 100 pounds: these are 5'9" to 6'4" and 180 to 215 pounds.
DatabaseWideRowIndex::Row* UnpackDatabaseTable0Row(DatabaseWideRowIndex::Row* destination,
                                                   const DatabaseCompactIndexRow* source)
{
    MEM_clear(destination, sizeof(*destination));
    PickName(destination->mFirstText, lbl_805B6B90[0], source->mFields.mMoreTraits >> 19 & 0x3FF,
             destination->mSecondText, lbl_805B6B90[1], source->mFields.mMoreTraits >> 8 & 0x3FF);

    int baseYear = GetDayDate(1).year;
    unsigned short year = source->mFields.mYearOffset + baseYear;
    int month = (source->mFields.mTraits >> 10 & 15) % 12;
    unsigned char day = (source->mFields.mTraits >> 4 & 31) % GetDaysInMonth(month, year) + 1;
    PackedCalendarDate birthday(day, month + 1, year);
    destination->mBirthday = GetDayNumber(birthday);
    destination->mStandard = source->mFields.mTraits >> 14;
    destination->mSalary = source->mFields.mFirstCode;
    destination->mContractLength = source->mFields.mSecondCode;
    destination->mHeight = (source->mFields.mTraits & 7) + 21;
    destination->mWeight = (source->mFields.mMoreTraits >> 29) * 5 + 80;
    destination->mJerseyNumber = (source->mFields.mMoreTraits & 127) % 100;
    destination->mAudioID = 0;
    destination->mFace = (source->mFields.mTraits >> 9 & 15) % 15 + 901;
    destination->mFace2004Style = 0;
    destination->mBoneProfile = (source->mFields.mTraits & 127) % 12 + 26;
    destination->mSkinTone = (source->mFields.mMoreTraits >> 27 & 15) % 11;
    destination->mHairStyle = (source->mFields.mMoreTraits >> 20 & 15) % 10;
    destination->mHairColour = (source->mFields.mMoreTraits >> 15 & 7) % 7;
    destination->mFacialHair = source->mFields.mMoreTraits >> 8 & 7;
    destination->mBodyType = source->mFields.mMoreTraits >> 3 & 3;
    destination->mHitting = ScaleStaffRating(source->mFields.mTraits >> 3 & 127);
    destination->mBaserunning = ScaleStaffRating(source->mFields.mMoreTraits >> 23 & 127);
    destination->mFielding = ScaleStaffRating(source->mFields.mMoreTraits >> 12 & 127);
    destination->mPitching = ScaleStaffRating(source->mFields.mMoreTraits >> 3 & 127);
    return destination;
}

// How many of a manager's columns are ratings.
int GetManagerRatingCount()
{
    return 4;
}

// The columns of a manager's four ratings.
int GetManagerRatingColumn(int index)
{
    const int columns[] = { MANAGER_HITTING, MANAGER_BASERUNNING, MANAGER_FIELDING, MANAGER_PITCHING };
    return columns[index];
}

// Loads the managers from their text file and marks each as one who came with the game.
void DatabaseTable0PrimaryDescriptor::LoadFromText()
{
    ClearRows();
    mIndex->LoadFromText();
    for (unsigned int row = 0; row < GetRowCount(); ++row)
        mIndex->WriteInt(MANAGER_LOADEDDB_NL, row, 1);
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

// Selects an available section and disables copying when a nonzero copy mask omits it.
bool cDatabaseTableManager::SelectTransferSection(unsigned int sections, unsigned int section,
                                                  unsigned int copySections, DatabaseBufferTransfer& transfer)
{
    if (sections & section) {
        transfer.SetSkipCopy(copySections != 0 && (section & copySections) == 0);
        return true;
    }
    return false;
}

// Transfers the four-byte marker at the end of a database section.
void cDatabaseTableManager::TransferSectionMarker(char*& cursor, DatabaseBufferTransfer& transfer)
{
    unsigned int marker = 0xBEEFF00D;
    transfer.TransferBytes(cursor, &marker, sizeof(marker));
}

// Allocates storage for the five primary tables before marking it active.
void cDatabaseTableManager::CreatePrimaryTableStorage()
{
    mTable0.DatabaseTable0PrimaryDescriptor::CreateStorage();
    mTable1.DatabaseTable1PrimaryDescriptor::CreateStorage();
    mTable2.DatabaseTable2PrimaryDescriptor::CreateStorage();
    mTable3.DatabaseTable3PrimaryDescriptor::CreateStorage();
    mTable4.DatabaseTable4PrimaryDescriptor::CreateStorage();
    mPrimaryStorageActive = 1;
}

// Clears the active marker before releasing the five primary tables.
void cDatabaseTableManager::ReleasePrimaryTableStorage()
{
    mPrimaryStorageActive = 0;
    mTable0.DatabaseTable0PrimaryDescriptor::ReleaseStorage();
    mTable1.DatabaseTable1PrimaryDescriptor::ReleaseStorage();
    mTable2.DatabaseTable2PrimaryDescriptor::ReleaseStorage();
    mTable3.DatabaseTable3PrimaryDescriptor::ReleaseStorage();
    mTable4.DatabaseTable4PrimaryDescriptor::ReleaseStorage();
}

// Clears the rows in the five numbered secondary tables.
void cDatabaseTableManager::ClearSecondaryTableRows()
{
    mTable0Storage.DatabaseTable0SecondaryDescriptor::ClearRows();
    mTable1Storage.DatabaseTable1SecondaryDescriptor::ClearRows();
    mTable2Storage.DatabaseTable2SecondaryDescriptor::ClearRows();
    mTable3Storage.DatabaseTable3SecondaryDescriptor::ClearRows();
    mTable4Storage.DatabaseTable4SecondaryDescriptor::ClearRows();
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

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable1PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

extern "C" DatabaseTable1Index::Row* fn_8052D9E0(DatabaseTable1Index::Row* destination,
    const DatabaseTable1StorageRow* source);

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

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable2PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

extern "C" DatabaseTable2Index::Row* fn_80530F0C(DatabaseTable2Index::Row* destination,
    const DatabaseTable2StorageRow* source);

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

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable3PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

extern "C" DatabaseTable3Index::Row* fn_8053DB30(DatabaseTable3Index::Row* destination,
    const DatabaseTable3StorageRow* source);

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

// Transfers the lookup and indexed rows through the same byte cursor.
void DatabaseTable4PrimaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

extern "C" DatabaseTable4Index::Row* fn_805997C4(DatabaseTable4Index::Row* destination,
    const DatabaseTable4StorageRow* source);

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

// Erases a key and its stored row in table 0.
int DatabaseTable0PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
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

// Erases a key and its stored row in table 1.
int DatabaseTable1PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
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

// Erases a key and its stored row in table 2.
int DatabaseTable2PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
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

// Erases a key and its stored row in table 3.
int DatabaseTable3PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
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

// Erases a key and its stored row in table 4.
int DatabaseTable4PrimaryDescriptor::EraseRow(unsigned int key)
{
    return EraseDatabaseDescriptorRow(mState, mIndex, key);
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

extern const char lbl_805B5748[];
extern const char lbl_805B2CB0[];

// Allocates missing lookup and row storage for table 0’s secondary descriptor.
void DatabaseTable0SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 902);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseCompactRowIndex(lbl_805B2CB0, mState, mRowCapacity);
}

// Allocates missing lookup and named row storage for the primary descriptor.
void DatabaseTable0PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 637);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseWideRowIndex(mSourceName, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 1's primary descriptor.
void DatabaseTable1PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1084);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable1Index(mSourceName, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 1's secondary descriptor.
void DatabaseTable1SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1253);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable1StorageIndex(lbl_805B2CB0, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 2's primary descriptor.
void DatabaseTable2PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1439);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable2Index(mSourceName, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 2's secondary descriptor.
void DatabaseTable2SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1608);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable2StorageIndex(lbl_805B2CB0, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 3's primary descriptor.
void DatabaseTable3PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1794);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable3Index(mSourceName, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 3's secondary descriptor.
void DatabaseTable3SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 1963);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable3StorageIndex(lbl_805B2CB0, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 4's primary descriptor.
void DatabaseTable4PrimaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 2149);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable4Index(mSourceName, mState, mRowCapacity);
}

// Allocates missing lookup and row storage for table 4's secondary descriptor.
void DatabaseTable4SecondaryDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(mRowCapacity, 0, 0, lbl_805B5748, 2318);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseTable4StorageIndex(lbl_805B2CB0, mState, mRowCapacity);
}

// Releases the hash table and row index for table 0.
void DatabaseTable0PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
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
        *source = LoadResource(lbl_80619764[localeIndex], 0, 14, 0);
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
            USTR_frombytes(lbl_806877CC, (const unsigned char*)message);
            return lbl_806877CC;
        }
        return text;
    }
    USTR_frombytes(lbl_806877CC, (const unsigned char*)"File Not Loaded");
    return 0;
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

// Moves source names to the secondary indexes after exchanging the two groups.
void cDatabaseTableManager::ExtendedDescriptor::PrepareSecondaryRows()
{
    DatabaseIndexGroup group = mGroups[0];
    char sourceName[16];
    mGroups[0] = mGroups[1];
    mGroups[1] = group;
    mGroups[0].mIndex->GetSourceName(sourceName);
    mGroups[1].mIndex->SetSourceName(sourceName);
    mGroups[0].mIndex->SetSourceName(lbl_805B2CB0);
    mGroups[0].mSubindexes[1]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[1]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[1]->SetSourceName(lbl_805B2CB0);
    mGroups[0].mSubindexes[0]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[0]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[0]->SetSourceName(lbl_805B2CB0);
    ClearSecondaryRows();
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

extern const char lbl_805B5828[];
extern const char lbl_805B5834[];
extern const char lbl_805B5840[];
extern const char lbl_805B5850[];
extern const char lbl_805B5860[];

// Allocates each missing extended store at the shared row capacity.
void cDatabaseTableManager::ExtendedDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 1800;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, lbl_805B5748, 2920);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryMainRowIndex(lbl_805B5828, mState, rowCapacity);
    if (!mGroups[0].mIndex)
        mGroups[0].mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryPairRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[1].mIndex)
        mGroups[1].mIndex = new ((cMemHeap*)0) DatabaseAuxiliaryPairRowIndex(lbl_805B5834, mState, rowCapacity);
    if (!mGroups[0].mSubindexes[1])
        mGroups[0].mSubindexes[1] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[0].mSubindexes[0])
        mGroups[0].mSubindexes[0] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[1].mSubindexes[1])
        mGroups[1].mSubindexes[1] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex(lbl_805B5840, mState, rowCapacity);
    if (!mGroups[1].mSubindexes[0])
        mGroups[1].mSubindexes[0] = new ((cMemHeap*)0) DatabaseAuxiliaryGroupRowIndex(lbl_805B5850, mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseAuxiliaryTailRowIndex(lbl_805B5860, mState, rowCapacity);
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

// Releases the hash table and row index for table 1.
void DatabaseTable1PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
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

// Releases the hash table and row index for table 2.
void DatabaseTable2PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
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

// Releases the hash table and row index for table 3.
void DatabaseTable3PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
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

// Releases the hash table and row index for table 4.
void DatabaseTable4PrimaryDescriptor::ReleaseStorage()
{
    ReleaseDatabaseDescriptorStorage(mState, mIndex);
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

extern "C" int fn_8059BE14(DatabaseStoredRow* record, int field, int omitThreshold);
extern "C" int fn_8059D5E8(DatabaseStoredRow* record, int field, int omitThreshold);
extern "C" int fn_8059D910(DatabaseStoredRow* record, int field, int omitThreshold);
extern "C" int fn_8059E5D0(DatabaseStoredRow* record, int field, int omitThreshold);
extern "C" int fn_8059E684(DatabaseStoredRow* record, int field, int omitThreshold);
extern "C" unsigned int fn_8059F680(const DatabaseStoredRow* record, int field);
extern "C" unsigned int fn_8059FA44(const DatabaseStoredRow* record, int field);
extern "C" unsigned int fn_8059FADC(const DatabaseStoredRow* record, int field);
extern "C" unsigned int fn_8059B3D4(const DatabaseStoredRow* record, int section, int index);
extern "C" unsigned int fn_8059B47C(const DatabaseStoredRow* record, int section, int index);
extern "C" void fn_8059AE4C(DatabaseStoredRow* row, int incrementFirstPartner, int incrementSecondPair, int incrementThirdPair);
extern "C" unsigned int fn_8059FC90(const DatabaseStoredRow* row, int field);
extern "C" void fn_8059AF50(DatabaseStoredRow* row, int section, int first, int second, int third);
extern "C" unsigned int fn_8059B308(const DatabaseStoredRow* row, int section, int index, int field);

// Sets a flag in the first packed group when its threshold condition permits it.
int cDatabaseTableManager::TrySetRowPrimaryFlag(unsigned int row, int field, int omitThreshold)
{
    return fn_8059BE14(mRows->GetRow(row), field, omitThreshold);
}

// Sets a flag in the second packed group when its threshold condition permits it.
int cDatabaseTableManager::TrySetRowSecondaryFlag(unsigned int row, int field, int omitThreshold)
{
    return fn_8059D5E8(mRows->GetRow(row), field, omitThreshold);
}

// Sets a flag in the extended group when its threshold condition permits it.
int cDatabaseTableManager::TrySetRowExtendedFlag(unsigned int row, int field, int omitThreshold)
{
    return fn_8059D910(mRows->GetRow(row), field, omitThreshold);
}

// Sets a flag in the tail group when its threshold condition permits it.
int cDatabaseTableManager::TrySetRowTailFlag(unsigned int row, int field, int omitThreshold)
{
    return fn_8059E5D0(mRows->GetRow(row), field, omitThreshold);
}

// Sets the auxiliary flag when its threshold condition permits it.
int cDatabaseTableManager::TrySetRowAuxiliaryFlag(unsigned int row, int field, int omitThreshold)
{
    return fn_8059E684(mRows->GetRow(row), field, omitThreshold);
}

// Reads the selected flag from the first packed group.
int cDatabaseTableManager::GetRowPrimaryFlag(unsigned int row, int field) const
{
    return ReadDatabaseStoredRowPrimaryFlag(mRows->GetRow(row), field);
}

// Reads the single status flag selected by field zero.
int cDatabaseTableManager::GetRowFlag60Bit8(unsigned int row, int field) const
{
    return ReadDatabaseStoredRowStatusFlag(mRows->GetRow(row), field);
}

// Reads the selected flag from the second packed group.
int cDatabaseTableManager::GetRowSecondaryFlag(unsigned int row, int field) const
{
    return ReadDatabaseStoredRowSecondaryFlag(mRows->GetRow(row), field);
}

// Reads the selected extended flag.
int cDatabaseTableManager::GetRowExtendedFlag(unsigned int row, int field) const
{
    return ReadDatabaseStoredRowExtendedFlag(mRows->GetRow(row), field);
}

// Reads the selected tail flag.
int cDatabaseTableManager::GetRowTailFlag(unsigned int row, int field) const
{
    return ReadDatabaseStoredRowTailFlag(mRows->GetRow(row), field);
}

// Returns the threshold associated with a flag in the first group.
unsigned int cDatabaseTableManager::GetRowPrimaryFlagThreshold(unsigned int row, int field) const
{
    return fn_8059F680(mRows->GetRow(row), field);
}

// Returns the threshold associated with a flag in the second group.
unsigned int cDatabaseTableManager::GetRowSecondaryFlagThreshold(unsigned int row, int field) const
{
    return fn_8059FA44(mRows->GetRow(row), field);
}

// Returns the threshold associated with an extended flag.
unsigned int cDatabaseTableManager::GetRowExtendedFlagThreshold(unsigned int row, int field) const
{
    return fn_8059FADC(mRows->GetRow(row), field);
}

// Counts active flags in the first packed group.
unsigned int cDatabaseTableManager::CountRowPrimaryFlags(unsigned int row) const
{
    return CountDatabaseStoredRowPrimaryFlags(mRows->GetRow(row));
}

// Counts active flags in the second packed group.
unsigned int cDatabaseTableManager::CountRowSecondaryFlags(unsigned int row) const
{
    return CountDatabaseStoredRowSecondaryFlags(mRows->GetRow(row));
}

// Counts active flags in the extended group.
unsigned int cDatabaseTableManager::CountRowExtendedFlags(unsigned int row) const
{
    return CountDatabaseStoredRowExtendedFlags(mRows->GetRow(row));
}

// Counts active flags in the tail group.
unsigned int cDatabaseTableManager::CountRowTailFlags(unsigned int row) const
{
    return CountDatabaseStoredRowTailFlags(mRows->GetRow(row));
}

// Returns the stored entry count for the selected section.
unsigned int cDatabaseTableManager::GetRowSectionCount(unsigned int row, int section) const
{
    return CountDatabaseStoredSectionEntries(mRows->GetRow(row), section);
}

// Reads the unsigned halfword at the start of the selected section entry.
unsigned int cDatabaseTableManager::GetRowSectionEntryHalfword(unsigned int row, int section, int index) const
{
    return fn_8059B3D4(mRows->GetRow(row), section, index);
}

// Reads the separate 32-bit word in the selected section entry.
unsigned int cDatabaseTableManager::GetRowSectionEntryWord(unsigned int row, int section, int index) const
{
    return fn_8059B47C(mRows->GetRow(row), section, index);
}

// Increments the base counter and selected counter pairs in an existing row.
void cDatabaseTableManager::IncrementRowCounterPairs(unsigned int row, int incrementFirstPartner, int incrementSecondPair, int incrementThirdPair)
{
    fn_8059AE4C(mRows->GetRow(row), incrementFirstPartner, incrementSecondPair, incrementThirdPair);
}

// Reads the threshold for a flag in the tail group.
unsigned int cDatabaseTableManager::GetRowTailFlagThreshold(unsigned int row, int field) const
{
    return fn_8059FC90(mRows->GetRow(row), field);
}

// Appends one entry to a stored row section.
void cDatabaseTableManager::AppendRowSectionEntry(unsigned int row, int section, int first, int second, int third)
{
    fn_8059AF50(mRows->GetRow(row), section, first, second, third);
}

// Returns the entry type selected by this section index.
int cDatabaseTableManager::GetRowSectionType(unsigned int row, int section) const
{
    return GetDatabaseStoredSectionType(mRows->GetRow(row), section);
}

// Returns the maximum number of entries for this section index.
int cDatabaseTableManager::GetRowSectionCapacity(unsigned int row, int section) const
{
    return GetDatabaseStoredSectionCapacity(mRows->GetRow(row), section);
}

// Copies the selected section entry text into the caller’s wide buffer.
void cDatabaseTableManager::ReadRowSectionEntryText(unsigned int row, int section, int index, unsigned short* output, int forwardedValue) const
{
    CopyDatabaseStoredRowSectionText(mRows->GetRow(row), section, index, output, forwardedValue);
}

// Reads a packed field from a stored row section entry.
unsigned int cDatabaseTableManager::GetRowSectionEntryField(unsigned int row, int section, int index, int field) const
{
    return fn_8059B308(mRows->GetRow(row), section, index, field);
}

// Sets the selected bit in the record's separate bit array.
void cDatabaseTableManager::SetRowBit(unsigned int row, unsigned int bit)
{
    SetDatabaseStoredRowBit(mRows->GetRow(row), bit);
}

// Reads one bit from the record's separate bit array.
int cDatabaseTableManager::TestRowBit(unsigned int row, unsigned int bit) const
{
    return TestDatabaseStoredRowBit(mRows->GetRow(row), bit);
}

// Returns the selected row index, or -1 when no row is selected.
int cDatabaseTableManager::GetSelectedStoredRow() const
{
    return mRows->mSelectedRow;
}

// Checks whether a valid row is marked dirty.
unsigned int cDatabaseTableManager::IsStoredRowDirty(unsigned int row) const
{
    return mRows->GetRow(row)->mFlags >> 31;
}

// Clears the dirty bit on the given row.
void cDatabaseTableManager::ClearStoredRowDirty(unsigned int row)
{
    mRows->GetRow(row)->mFlags &= 0x7FFFFFFFU;
}

// Marks a valid row as changed.
void cDatabaseTableManager::MarkStoredRowDirty(unsigned int row)
{
    mRows->GetRow(row)->mFlags |= 0x80000000U;
}

// Returns the number of rows in the contiguous store.
unsigned int cDatabaseTableManager::GetStoredRowCount() const
{
    return mRows->mCount;
}

extern "C" unsigned int fn_8059A1DC(DatabaseLinkStore* store, const DatabaseLinkRow* row);
extern "C" unsigned int fn_8059A40C(DatabaseLinkStore* store, unsigned int firstWord, unsigned int secondWord, unsigned short tag);
extern "C" unsigned int fn_8059A4FC(DatabaseLinkStore* store, unsigned int firstWord, unsigned int secondWord, unsigned short tag);
extern "C" int fn_8052DEE8(DatabaseCompactRows* store, const DatabaseCompactRow* row);
extern "C" void fn_8052DFDC(DatabaseCompactRows* store, unsigned int row);

// Writes the label and its accompanying word, returning the written index or -1.
int cDatabaseTableManager::StoreRowLabelAndWord(const unsigned short* text, unsigned int word)
{
    return StoreDatabaseRowLabelAndWord(mRows, text, word);
}

// Returns an active row's mutable payload, with null for an invalid index.
cHighScores* cDatabaseTableManager::GetStoredRowPayload(int row) const
{
    DatabaseStoredRows* rows = mRows;
    if (row >= 0 && row < (int)rows->mCount)
        return GetDatabaseStoredRowPayload(rows->GetRowUnchecked(row));
    return 0;
}

// Copies a stored row label into the caller's 16-bit buffer.
void cDatabaseTableManager::CopyLabelRowText(unsigned int row, unsigned short* text, unsigned int capacity) const
{
    CopyDatabaseLabelRowText(mLabelRows->GetRow(row), text, capacity);
}

// Reads the stored word for a valid label row.
unsigned int cDatabaseTableManager::GetLabelRowWord(unsigned int row) const
{
    return mLabelRows->GetRow(row)->mWord;
}

// Replaces the stored word for a valid label row.
void cDatabaseTableManager::SetLabelRowWord(unsigned int row, unsigned int word)
{
    mLabelRows->GetRow(row)->mWord = word;
}

// Adds a label to the fixed-capacity store and returns its row index.
int cDatabaseTableManager::AppendLabelRow(const unsigned short* text)
{
    return AppendDatabaseLabelRow(mLabelRows, text);
}

// Returns the number of active label rows.
unsigned int cDatabaseTableManager::CountLabelRows() const
{
    return mLabelRows->mCount;
}

// Clears the label store and its active count.
void cDatabaseTableManager::ClearLabelRows()
{
    ClearDatabaseLabelRows(mLabelRows);
}

// Checks the stored label words for a matching value.
int cDatabaseTableManager::HasLabelRowWord(unsigned int word) const
{
    for (unsigned int row = 0; row < CountLabelRows(); ++row) {
        if (GetLabelRowWord(row) == word)
            return 1;
    }
    return 0;
}

// Takes all games off the schedule of a level.
void cDatabaseTableManager::ClearSchedule(int level)
{
    mPairedRows[level]->Clear();
}

// Puts a game at the end of the schedule of a level, and gives its place there.
unsigned int cDatabaseTableManager::AddGame(int level, unsigned int homeTeam, unsigned int awayTeam,
                                                    int day, int time, int mark)
{
    return mPairedRows[level]->Append(homeTeam, awayTeam, day, time, mark);
}

// Marks a game as one whose result has been taken in.
void cDatabaseTableManager::MarkGamePlayed(int level, unsigned int game)
{
    mPairedRows[level]->MarkRow(game);
}

// Whether all games of a level have been played.
int cDatabaseTableManager::IsScheduleOver(int level) const
{
    return mPairedRows[level]->GetCodeBoundary().mIsOver;
}

// The day of the next game that is played at any level.
int cDatabaseTableManager::GetCurrentDay() const
{
    int day = 0;
    GetCurrentDayAndTime(&day, 0);
    return day;
}

// The time of day of that game.
int cDatabaseTableManager::GetCurrentTime() const
{
    int time = 0;
    GetCurrentDayAndTime(0, &time);
    return time;
}

// The first game of a level that has not been played.
unsigned int cDatabaseTableManager::GetNextGame(int level) const
{
    return mPairedRows[level]->FindCodeBoundary();
}

// How many games a level has.
unsigned int cDatabaseTableManager::CountGames(int level) const
{
    return mPairedRows[level]->GetCount();
}

// The last game of a level, or -1 when it has none.
int cDatabaseTableManager::GetLastGame(int level) const
{
    return mPairedRows[level]->GetLastIndex();
}

// One of the two teams of a game: 0 for the one at home.
unsigned int cDatabaseTableManager::GetGameTeam(unsigned int game, int side, int level) const
{
    return mPairedRows[level]->GetTeam(game, side);
}

// The day a game is on.
unsigned short cDatabaseTableManager::GetGameDay(unsigned int game, int level) const
{
    return mPairedRows[level]->GetDay(game);
}

// The time of day a game starts, in minutes.
unsigned int cDatabaseTableManager::GetGameTime(unsigned int game, int level) const
{
    return mPairedRows[level]->GetTime(game);
}

// Whether a game was marked when it was put on the schedule.
unsigned int cDatabaseTableManager::GetGameMark(unsigned int game, int level) const
{
    return mPairedRows[level]->GetMark(game);
}

// How many innings a game took, or 0 when it has not been played.
unsigned int cDatabaseTableManager::GetGameInnings(unsigned int game, int level) const
{
    return mPairedRows[level]->GetInnings(game);
}

// Whether a game has been played.
int cDatabaseTableManager::IsGamePlayed(unsigned int game, int level) const
{
    return mPairedRows[level]->IsPlayed(game);
}

// Returns the active count in the link store.
unsigned int cDatabaseTableManager::CountLinkRows() const
{
    return mLinkRows->mLinkCount;
}

// Clears the link store and both of its companion lists.
void cDatabaseTableManager::ClearLinkRows()
{
    fn_8059A580(mLinkRows);
}

// Resets both allocated collections together.
void cDatabaseTableManager::ClearLinkAndCompactRows()
{
    fn_8059A580(mLinkRows);
    mCompactRows->Clear();
}

// Copies a valid row's header into the caller's two words and tag.
void cDatabaseTableManager::CopyLinkRowHeader(unsigned int row, unsigned int* firstWord,
                                               unsigned int* secondWord, unsigned short* tag) const
{
    ReadDatabaseLinkRowKeysAndTag(mLinkRows, row, firstWord, secondWord, tag);
}

// Returns the value count for the selected section of a link row.
unsigned int cDatabaseTableManager::CountLinkRowSectionValues(unsigned int row, unsigned int section) const
{
    return CountDatabaseLinkRowSectionWords(mLinkRows, row, section);
}

// Reads a section value, returning zero for an absent row or value.
unsigned int cDatabaseTableManager::GetLinkRowSectionValue(unsigned int row, unsigned int section,
                                                           unsigned char index) const
{
    return GetDatabaseLinkRowSectionWord(mLinkRows, row, section, index);
}

// Returns the row's zero-extended tag.
unsigned int cDatabaseTableManager::GetLinkRowTag(unsigned int row) const
{
    return GetDatabaseLinkRowTag(mLinkRows, row);
}

// Appends a link row, copying the supplied record when present.
unsigned int cDatabaseTableManager::AppendLinkRow(const DatabaseLinkRow* row)
{
    return fn_8059A1DC(mLinkRows, row);
}

// Returns the active count in the first companion link list.
unsigned int cDatabaseTableManager::CountFirstLinkListRows() const
{
    return mLinkRows->mFirstListCount;
}

// Reads the first word in the selected first-list entry.
unsigned int cDatabaseTableManager::GetFirstLinkListRowFirstWord(unsigned int row) const
{
    return GetDatabaseFirstLinkListFirstWord(mLinkRows, row);
}

// Reads the second word in the selected first-list entry.
unsigned int cDatabaseTableManager::GetFirstLinkListRowSecondWord(unsigned int row) const
{
    return GetDatabaseFirstLinkListSecondWord(mLinkRows, row);
}

// Reads the zero-extended tag in the selected first-list entry.
unsigned int cDatabaseTableManager::GetFirstLinkListRowTag(unsigned int row) const
{
    return GetDatabaseFirstLinkListTag(mLinkRows, row);
}

// Appends two words and a tag to the bounded first list.
unsigned int cDatabaseTableManager::AppendFirstLinkListRow(unsigned int firstWord, unsigned int secondWord, unsigned short tag)
{
    return fn_8059A40C(mLinkRows, firstWord, secondWord, tag);
}

// Returns the active count in the second companion link list.
unsigned int cDatabaseTableManager::CountSecondLinkListRows() const
{
    return mLinkRows->mSecondListCount;
}

// Reads the first word in the selected second-list entry.
unsigned int cDatabaseTableManager::GetSecondLinkListRowFirstWord(unsigned int row) const
{
    return GetDatabaseSecondLinkListFirstWord(mLinkRows, row);
}

// Reads the second word in the selected second-list entry.
unsigned int cDatabaseTableManager::GetSecondLinkListRowSecondWord(unsigned int row) const
{
    return GetDatabaseSecondLinkListSecondWord(mLinkRows, row);
}

// Reads the zero-extended tag in the selected second-list entry.
unsigned int cDatabaseTableManager::GetSecondLinkListRowTag(unsigned int row) const
{
    return GetDatabaseSecondLinkListTag(mLinkRows, row);
}

// Appends two words and a tag to the bounded second list.
unsigned int cDatabaseTableManager::AppendSecondLinkListRow(unsigned int firstWord, unsigned int secondWord, unsigned short tag)
{
    return fn_8059A4FC(mLinkRows, firstWord, secondWord, tag);
}

// Copies a record into the compact-row store and returns the selected index.
int cDatabaseTableManager::AppendCompactRow(const DatabaseCompactRow* row)
{
    return fn_8052DEE8(mCompactRows, row);
}

// Removes a valid compact-row index and closes the gap.
void cDatabaseTableManager::RemoveCompactRow(unsigned int row)
{
    fn_8052DFDC(mCompactRows, row);
}

// Returns the active count in the compact-row store.
unsigned int cDatabaseTableManager::CountCompactRows() const
{
    return mCompactRows->mCount;
}

// Returns a compact row by index, with null for an absent row.
DatabaseCompactRow* cDatabaseTableManager::GetCompactRow(unsigned int row) const
{
    return mCompactRows->GetRow(row);
}

// Clears the compact rows and resets their count.
void cDatabaseTableManager::ClearCompactRows()
{
    mCompactRows->Clear();
}

// The callers supply a key that resolves to an existing row.
inline DatabaseIndexedRow* DatabaseIndexedRowStore::GetRow(unsigned int key) const
{
    int index = this->FindRowIndex(key);
    return mRows + index;
}

// How many positions a lineup has, the designated hitter included.
int cDatabaseTableManager::CountPositions(unsigned int teamID, unsigned int) const
{
    mKeyLookupTable.mIndexedRows->FindRowIndex(teamID);
    return 10;
}

// How many batters a lineup has.
int cDatabaseTableManager::CountBatters(unsigned int teamID, unsigned int) const
{
    mKeyLookupTable.mIndexedRows->FindRowIndex(teamID);
    return 9;
}

// Whether a player has a position in a lineup.
int cDatabaseTableManager::IsFielder(unsigned int teamID, unsigned int playerID, unsigned int lineup) const
{
    PlayerPosition position;
    return FindFielder(teamID, playerID, lineup, &position);
}

// Finds the place in the batting order where a player bats in a lineup.
int cDatabaseTableManager::FindBatter(unsigned int teamID, unsigned int playerID, unsigned int lineup, int* spot) const
{
    int count = CountBatters(teamID, lineup);
    *spot = 0;
    while (*spot < count) {
        if (GetBatter(teamID, lineup, *spot) == playerID)
            return 1;
        ++*spot;
    }
    return 0;
}

// Whether a player bats in a lineup.
int cDatabaseTableManager::IsBatter(unsigned int teamID, unsigned int playerID, unsigned int lineup) const
{
    int spot;
    return FindBatter(teamID, playerID, lineup, &spot);
}

// Starts every team's rotation over with its first starter.
void cDatabaseTableManager::ResetRotations()
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    for (unsigned int index = 0; index < rows->mCount; ++index)
        DatabaseIndexedRowResetSequenceCursor(&rows->mRows[index]);
}

// How many of the five places in the rotation are taken.
int cDatabaseTableManager::CountStarters(unsigned int teamID) const
{
    return DatabaseIndexedRowCountSequenceWords(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// The pitcher at a place in the rotation, or 0 for none.
unsigned int cDatabaseTableManager::GetStarter(unsigned int teamID, unsigned int place) const
{
    return ReadDatabaseIndexedRowSequenceWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), place);
}

// The roster place of the pitcher at a place in the rotation.
unsigned char cDatabaseTableManager::GetStarterIndex(unsigned int teamID, unsigned int place) const
{
    return static_cast<unsigned char>(
        DatabaseIndexedRowGetSequenceIndex(mKeyLookupTable.mIndexedRows->GetRow(teamID), place));
}

// The pitcher who starts the next game, or 0 for none.
unsigned int cDatabaseTableManager::GetNextStarter(unsigned int teamID) const
{
    return ReadDatabaseIndexedRowCurrentWord(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// The roster place of the pitcher who starts the next game, or 0xFF for none.
unsigned char cDatabaseTableManager::GetNextStarterIndex(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mRotation.mValues[rows->mRows[index].mRotation.mPosition];
}

// Puts a pitcher at the first free place in the rotation.
void cDatabaseTableManager::AddStarter(unsigned int teamID, unsigned int playerID)
{
    AppendDatabaseIndexedRowSequenceWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// Puts a pitcher at a place in the rotation, or nobody for 0.
void cDatabaseTableManager::SetStarter(unsigned int teamID, unsigned int playerID, unsigned int place)
{
    SetDatabaseIndexedRowSequenceWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID, place);
}

// Makes the next pitcher in the rotation the next starter. The first follows the last.
void cDatabaseTableManager::AdvanceRotation(unsigned int teamID)
{
    AdvanceDatabaseIndexedRowSequence(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// Makes a pitcher of the rotation the next starter.
void cDatabaseTableManager::SetNextStarter(unsigned int teamID, unsigned int playerID)
{
    SelectDatabaseIndexedRowSequenceWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// Finds a pitcher's place in the rotation.
int cDatabaseTableManager::FindStarter(unsigned int teamID, unsigned int playerID, int* place) const
{
    for (*place = 0; *place < NUM_ROTATION_PLACES; ++*place) {
        if (GetStarter(teamID, *place) == playerID)
            return 1;
    }
    return 0;
}

// Whether a pitcher is in the rotation.
bool cDatabaseTableManager::IsStarter(unsigned int teamID, unsigned int playerID) const
{
    return FindDatabaseIndexedRowSequenceWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID) != -1;
}

// Puts a pitcher at the end of a team's long relievers if there is room.
void cDatabaseTableManager::AddLongReliever(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].AddReliever(RELIEF_LONG, playerID);
}

// Finds a pitcher's place among the long relievers.
int cDatabaseTableManager::FindLongReliever(unsigned int teamID, unsigned int playerID, int* place) const
{
    for (*place = 0; *place < CountLongRelievers(teamID); ++*place) {
        if (GetLongReliever(teamID, *place) == playerID)
            return 1;
    }
    return 0;
}

// Whether a pitcher is a long reliever.
int cDatabaseTableManager::IsLongReliever(unsigned int teamID, unsigned int playerID) const
{
    int place;
    return FindLongReliever(teamID, playerID, &place);
}

// Finds a pitcher's place among the middle relievers.
int cDatabaseTableManager::FindMiddleReliever(unsigned int teamID, unsigned int playerID, int* place) const
{
    for (*place = 0; *place < CountMiddleRelievers(teamID); ++*place) {
        if (GetMiddleReliever(teamID, *place) == playerID)
            return 1;
    }
    return 0;
}

// Whether a pitcher is a middle reliever.
int cDatabaseTableManager::IsMiddleReliever(unsigned int teamID, unsigned int playerID) const
{
    int place;
    return FindMiddleReliever(teamID, playerID, &place);
}

// Finds a pitcher's place among the setup men.
int cDatabaseTableManager::FindSetupMan(unsigned int teamID, unsigned int playerID, int* place) const
{
    for (*place = 0; *place < CountSetupMen(teamID); ++*place) {
        if (GetSetupMan(teamID, *place) == playerID)
            return 1;
    }
    return 0;
}

// Whether a pitcher is a setup man.
int cDatabaseTableManager::IsSetupMan(unsigned int teamID, unsigned int playerID) const
{
    int place;
    return FindSetupMan(teamID, playerID, &place);
}

// Finds a pitcher's place among the closers.
int cDatabaseTableManager::FindCloser(unsigned int teamID, unsigned int playerID, int* place) const
{
    for (*place = 0; *place < CountClosers(teamID); ++*place) {
        if (GetCloser(teamID, *place) == playerID)
            return 1;
    }
    return 0;
}

// Whether a pitcher is a closer.
int cDatabaseTableManager::IsCloser(unsigned int teamID, unsigned int playerID) const
{
    int place;
    return FindCloser(teamID, playerID, &place);
}

// Takes a pitcher out of a team's setup men. The ones behind move up.
void cDatabaseTableManager::RemoveSetupMan(unsigned int teamID, unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].RemoveSetupMan(playerID);
}

// Whether a player is on the roster of a team.
bool cDatabaseTableManager::IsOnTeam(unsigned int playerID, unsigned int teamID) const
{
    return static_cast<unsigned char>(
               FindDatabaseIndexedRowByteIndex(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID))
        != NO_ROSTER_INDEX;
}

// Takes a player off a team's roster and out of its lineups and lists.
void cDatabaseTableManager::RemoveTeamPlayer(unsigned int teamID, unsigned int playerID)
{
    fn_8053B450(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// Takes everybody off a team. The two disabled lists can stay as they are.
void cDatabaseTableManager::ClearRoster(unsigned int teamID, int keepDisabled)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    ResetDatabaseIndexedRowAt(rows, index, keepDisabled);
}

// Offers a player to other teams, if fewer than three are offered already.
int cDatabaseTableManager::AddToTradeBlock(unsigned int teamID, unsigned int playerID)
{
    return IndexedRowAppendTailWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// Stops offering a player to other teams.
void cDatabaseTableManager::RemoveFromTradeBlock(unsigned int teamID, unsigned int playerID)
{
    IndexedRowRemoveTailWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// How many players a team offers to others.
unsigned int cDatabaseTableManager::CountTradeBlock(unsigned int teamID) const
{
    return IndexedRowCountTailWords(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// Stops offering all players of a team.
void cDatabaseTableManager::ClearTradeBlock(unsigned int teamID)
{
    IndexedRowClearTailWords(mKeyLookupTable.mIndexedRows->GetRow(teamID));
}

// Whether a team offers a player to others.
int cDatabaseTableManager::IsOnTradeBlock(unsigned int teamID, unsigned int playerID) const
{
    return IndexedRowHasTailWord(mKeyLookupTable.mIndexedRows->GetRow(teamID), playerID);
}

// Puts a player on one of the two disabled lists of a team, from a day on, if there is room.
int cDatabaseTableManager::AddDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID,
                                             unsigned int day)
{
    return IndexedRowAppendPair(mKeyLookupTable.mIndexedRows->GetRow(teamID), list, playerID, day);
}

// Takes a player off a disabled list.
void cDatabaseTableManager::RemoveDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID)
{
    IndexedRowRemovePair(mKeyLookupTable.mIndexedRows->GetRow(teamID), list, playerID);
}

// How many players are on a disabled list.
unsigned int cDatabaseTableManager::CountDisabledPlayers(unsigned int teamID, unsigned int list) const
{
    return IndexedRowCountPairs(mKeyLookupTable.mIndexedRows->GetRow(teamID), list);
}

// Writes the stored scalar for its supported field selector.
void cDatabaseTableManager::SetStoredScalar(int field, unsigned int word)
{
    WriteDatabaseScalar(mScalarStore, field, word);
}

// Reads the stored scalar, or zero for an unsupported field selector.
unsigned int cDatabaseTableManager::GetStoredScalar(int field) const
{
    return ReadDatabaseScalar(mScalarStore, field);
}

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupByteRowIndex::DatabaseLookupByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey(lbl_805B3B4C);
}

// Releases the owned 4-byte backing rows before the base destructor runs.
DatabaseLookupByteRowIndex::~DatabaseLookupByteRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears the four byte columns of an allocated lookup row.
void DatabaseLookupByteRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Returns empty default text in the caller's output buffer.
char* DatabaseLookupByteRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Leaves the row intact because this index has no text field to write.
void DatabaseLookupByteRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Returns empty default text in the caller's output buffer.
char* DatabaseAuxiliaryMainRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Leaves the row intact because this index has no text field to write.
void DatabaseAuxiliaryMainRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Returns empty default text in the caller's output buffer.
char* DatabaseAuxiliaryTailRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Leaves the row intact because this index has no text field to write.
void DatabaseAuxiliaryTailRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Returns empty default text in the caller's output buffer.
char* DatabaseAuxiliaryPairRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Leaves the row intact because this index has no text field to write.
void DatabaseAuxiliaryPairRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Returns empty default text in the caller's output buffer.
char* DatabaseAuxiliaryGroupRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// Leaves the row intact because this index has no text field to write.
void DatabaseAuxiliaryGroupRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Reads one of the four byte columns, with zero for an unsupported row or field.
int DatabaseLookupByteRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mBytes[0];
            break;
        case 1:
            value = mRows[row].mBytes[1];
            break;
        case 2:
            value = mRows[row].mBytes[2];
            break;
        case 3:
            value = mRows[row].mBytes[3];
            break;
        }
    }
    return value;
}

// The highest number of a column, which these rows leave at 0 for all four.
int DatabaseLookupByteRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    }
    return value;
}

// The lowest number of a column: 0 for all four.
int DatabaseLookupByteRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    }
    return value;
}

extern float (DatabaseLookupByteRowIndex::*const lbl_805B6DD8[])(unsigned int);

// Evaluates a floating-point column for the selected row.
float DatabaseLookupByteRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*lbl_805B6DD8[field])(row);
}

// Adds integer columns 0 and 2 as floating-point values.
float DatabaseLookupByteRowIndex::SumIntegerColumns02(unsigned int row)
{
    float first = ReadInt(0, row);
    float second = ReadInt(2, row);
    return first + second;
}

// Adds integer columns 1 and 3 as floating-point values.
float DatabaseLookupByteRowIndex::SumIntegerColumns13(unsigned int row)
{
    float first = ReadInt(1, row);
    float second = ReadInt(3, row);
    return first + second;
}

// Adds the floating-point values for columns 3 and 4.
float DatabaseLookupByteRowIndex::SumFloatColumns34(unsigned int row)
{
    float first = ReadFloat(3, row);
    float second = ReadFloat(4, row);
    return first + second;
}

// Adds integer columns 0 and 1 as floating-point values.
float DatabaseLookupByteRowIndex::SumIntegerColumns01(unsigned int row)
{
    float first = ReadInt(0, row);
    float second = ReadInt(1, row);
    return first + second;
}

// Adds integer columns 2 and 3 as floating-point values.
float DatabaseLookupByteRowIndex::SumIntegerColumns23(unsigned int row)
{
    float first = ReadInt(2, row);
    float second = ReadInt(3, row);
    return first + second;
}

// Returns floating-point column 0 as a fraction of its sum with column 1, with zero for a nonpositive total.
float DatabaseLookupByteRowIndex::ReadFloatColumn0Share(unsigned int row)
{
    float first = ReadFloat(0, row);
    float second = ReadFloat(1, row);
    float total = first + second;
    float fraction = total > 0.0f ? first / total : 0.0f;
    return fraction;
}

// Returns integer column 0 as a fraction of its sum with column 1, with zero for a nonpositive total.
float DatabaseLookupByteRowIndex::ReadIntegerColumn0Share(unsigned int row)
{
    float first = ReadInt(0, row);
    float second = ReadInt(1, row);
    float total = first + second;
    float fraction = total > 0.0f ? first / total : 0.0f;
    return fraction;
}

// Returns integer column 2 as a fraction of its sum with column 3, with zero for a nonpositive total.
float DatabaseLookupByteRowIndex::ReadIntegerColumn2Share(unsigned int row)
{
    float first = ReadInt(2, row);
    float second = ReadInt(3, row);
    float total = first + second;
    float fraction = total > 0.0f ? first / total : 0.0f;
    return fraction;
}

// Stores a byte column, saturating values to its unsigned range.
void DatabaseLookupByteRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mBytes[0] = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mBytes[1] = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mBytes[2] = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mBytes[3] = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    }
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseLookupByteRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseWideRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseCompactRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseExtendedMainRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the index object without following its backing-row pointer.
unsigned int DatabaseRow28Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseExtendedSideRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseAuxiliaryMainRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseAuxiliaryTailRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseAuxiliaryPairRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Checksums the native index record without following its row pointer.
unsigned int DatabaseAuxiliaryGroupRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupMainRowIndex::DatabaseLookupMainRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey(lbl_805B3B4C);
}

// Releases the owned 60-byte backing rows before the base destructor runs.
DatabaseLookupMainRowIndex::~DatabaseLookupMainRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears a complete backing row if the slot exists.
void DatabaseLookupMainRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reports a nonzero upper bound only for the last two integer fields.
int DatabaseLookupMainRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    case 28:
        value = 0;
        break;
    case 29:
        value = 0;
        break;
    case 30:
        value = 0;
        break;
    case 31:
        value = 0;
        break;
    case 32:
        value = 0;
        break;
    case 33:
        value = 0;
        break;
    case 34:
        value = 0;
        break;
    case 35:
        value = 0;
        break;
    case 36:
        value = 0;
        break;
    case 37:
        value = 0;
        break;
    case 38:
        value = 0;
        break;
    case 39:
        value = 0;
        break;
    case 40:
        value = 0;
        break;
    case 41:
        value = 0;
        break;
    case 42:
        value = 0;
        break;
    case 43:
        value = 0;
        break;
    case 44:
        value = 0;
        break;
    case 45:
        value = 0;
        break;
    case 46:
        value = 0;
        break;
    case 47:
        value = 0;
        break;
    case 48:
        value = 0;
        break;
    case 49:
        value = 0;
        break;
    case 50:
        value = 0;
        break;
    case 51:
        value = 0;
        break;
    case 52:
        value = 0;
        break;
    case 53:
        value = 0;
        break;
    case 54:
        value = 5;
        break;
    case 55:
        value = 5;
        break;
    }
    return value;
}

// The integer fields use a zero lower bound.
int DatabaseLookupMainRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    case 12:
        value = 0;
        break;
    case 13:
        value = 0;
        break;
    case 14:
        value = 0;
        break;
    case 15:
        value = 0;
        break;
    case 16:
        value = 0;
        break;
    case 17:
        value = 0;
        break;
    case 18:
        value = 0;
        break;
    case 19:
        value = 0;
        break;
    case 20:
        value = 0;
        break;
    case 21:
        value = 0;
        break;
    case 22:
        value = 0;
        break;
    case 23:
        value = 0;
        break;
    case 24:
        value = 0;
        break;
    case 25:
        value = 0;
        break;
    case 26:
        value = 0;
        break;
    case 27:
        value = 0;
        break;
    case 28:
        value = 0;
        break;
    case 29:
        value = 0;
        break;
    case 30:
        value = 0;
        break;
    case 31:
        value = 0;
        break;
    case 32:
        value = 0;
        break;
    case 33:
        value = 0;
        break;
    case 34:
        value = 0;
        break;
    case 35:
        value = 0;
        break;
    case 36:
        value = 0;
        break;
    case 37:
        value = 0;
        break;
    case 38:
        value = 0;
        break;
    case 39:
        value = 0;
        break;
    case 40:
        value = 0;
        break;
    case 41:
        value = 0;
        break;
    case 42:
        value = 0;
        break;
    case 43:
        value = 0;
        break;
    case 44:
        value = 0;
        break;
    case 45:
        value = 0;
        break;
    case 46:
        value = 0;
        break;
    case 47:
        value = 0;
        break;
    case 48:
        value = 0;
        break;
    case 49:
        value = 0;
        break;
    case 50:
        value = 0;
        break;
    case 51:
        value = 0;
        break;
    case 52:
        value = 0;
        break;
    case 53:
        value = 0;
        break;
    case 54:
        value = 0;
        break;
    case 55:
        value = 0;
        break;
    }
    return value;
}

// Reads the selected packed integer field from an allocated lookup row.
int DatabaseLookupMainRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        case 12:
            value = mRows[row].mField12;
            break;
        case 13:
            value = mRows[row].mField13;
            break;
        case 14:
            value = mRows[row].mField14;
            break;
        case 15:
            value = mRows[row].mField15;
            break;
        case 16:
            value = mRows[row].mField16;
            break;
        case 17:
            value = mRows[row].mField17;
            break;
        case 18:
            value = mRows[row].mField18;
            break;
        case 19:
            value = mRows[row].mField19;
            break;
        case 20:
            value = mRows[row].mField20;
            break;
        case 21:
            value = mRows[row].mField21;
            break;
        case 22:
            value = mRows[row].mField22;
            break;
        case 23:
            value = mRows[row].mField23;
            break;
        case 24:
            value = mRows[row].mField24;
            break;
        case 25:
            value = mRows[row].mField25;
            break;
        case 26:
            value = mRows[row].mField26;
            break;
        case 27:
            value = mRows[row].mField27;
            break;
        case 28:
            value = mRows[row].mField28;
            break;
        case 29:
            value = mRows[row].mField29;
            break;
        case 30:
            value = mRows[row].mField30;
            break;
        case 31:
            value = mRows[row].mField31;
            break;
        case 32:
            value = mRows[row].mField32;
            break;
        case 33:
            value = mRows[row].mField33;
            break;
        case 34:
            value = mRows[row].mField34;
            break;
        case 35:
            value = mRows[row].mField35;
            break;
        case 36:
            value = mRows[row].mField36;
            break;
        case 37:
            value = mRows[row].mField37;
            break;
        case 38:
            value = mRows[row].mField38;
            break;
        case 39:
            value = mRows[row].mField39;
            break;
        case 40:
            value = mRows[row].mField40;
            break;
        case 41:
            value = mRows[row].mField41;
            break;
        case 42:
            value = mRows[row].mField42;
            break;
        case 43:
            value = mRows[row].mField43;
            break;
        case 44:
            value = mRows[row].mField44;
            break;
        case 45:
            value = mRows[row].mField45;
            break;
        case 46:
            value = mRows[row].mField46;
            break;
        case 47:
            value = mRows[row].mField47;
            break;
        case 48:
            value = mRows[row].mField48;
            break;
        case 49:
            value = mRows[row].mField49;
            break;
        case 50:
            value = mRows[row].mField50;
            break;
        case 51:
            value = mRows[row].mField51;
            break;
        case 52:
            value = mRows[row].mField52;
            break;
        case 53:
            value = mRows[row].mField53;
            break;
        case 54:
            value = mRows[row].mField54;
            break;
        case 55:
            value = mRows[row].mField55;
            break;
        }
    }
    return value;
}

// Copies one of the four stored strings from an allocated lookup row.
char* DatabaseLookupMainRowIndex::ReadText(int field, unsigned int row, char* output)
{
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case TEAMTEXT_ID:
            strcpy(output, mRows[row].mID);
            break;
        case TEAMTEXT_NAME:
            strcpy(output, mRows[row].mName);
            break;
        case TEAMTEXT_ABBREVIATION:
            strcpy(output, mRows[row].mAbbreviation);
            break;
        case TEAMTEXT_CITY:
            strcpy(output, mRows[row].mCity);
            break;
        }
    }
    return output;
}

typedef float (DatabaseLookupMainRowIndex::*LookupMainFloatReader)(unsigned int row);
extern const LookupMainFloatReader lbl_805B6DA0[5];

// Dispatches the row to the float reader for this field.
float DatabaseLookupMainRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*lbl_805B6DA0[field])(row);
}

// The room for each of the four strings, with the zero at the end.
extern const int lbl_805B6DC8[4];

// Stores one of the four strings, cut to the room for it. A string of exactly that length is not cut, and
// its zero lands on the first byte after the room.
void DatabaseLookupMainRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    if (length > lbl_805B6DC8[field])
        length = lbl_805B6DC8[field] - 1;

    switch ((unsigned int)field) {
    case TEAMTEXT_ID:
        strncpy(mRows[row].mID, text, length);
        mRows[row].mID[length] = 0;
        break;
    case TEAMTEXT_NAME:
        strncpy(mRows[row].mName, text, length);
        mRows[row].mName[length] = 0;
        break;
    case TEAMTEXT_ABBREVIATION:
        strncpy(mRows[row].mAbbreviation, text, length);
        mRows[row].mAbbreviation[length] = 0;
        break;
    case TEAMTEXT_CITY:
        strncpy(mRows[row].mCity, text, length);
        mRows[row].mCity[length] = 0;
        break;
    }
}

// How well the club hits: the contact and half the power of each player, against left-handers and
// right-handers alike.
float DatabaseLookupMainRowIndex::ReadHittingAverage(unsigned int row)
{
    cDatabaseTableManager* database = lbl_8061930C;
    char name[24];
    unsigned int teamID = HashTableKey(ReadText(TEAMTEXT_ID, row, name));
    float total = 0.0f;
    int players = database->CountTeamPlayers(teamID);
    unsigned int count = players;
    for (unsigned int i = 0; i < players; ++i) {
        unsigned int playerID = database->GetTeamPlayer(teamID, i);
        float contact =
            (database->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_CONTACT, playerID, SPLIT_LEFT)
             + database->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_CONTACT, playerID, SPLIT_RIGHT))
            * 0.5f;
        float power =
            (database->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_POWER, playerID, SPLIT_LEFT)
             + database->GetAuxiliarySecondaryNormalizedFieldByKey(LRATTRIB_POWER, playerID, SPLIT_RIGHT))
            * 0.5f;
        total += contact + power * 0.5f;
    }
    total /= count;
    return CLAMP(total, 0.0f, 1.0f);
}

// How well the club fields.
float DatabaseLookupMainRowIndex::ReadFieldingAverage(unsigned int row)
{
    cDatabaseTableManager* database = lbl_8061930C;
    char name[24];
    unsigned int teamID = HashTableKey(ReadText(TEAMTEXT_ID, row, name));
    float total = 0.0f;
    int players = database->CountTeamPlayers(teamID);
    unsigned int count = players;
    for (unsigned int i = 0; i < players; ++i)
        total += database->GetAuxiliaryNormalizedFieldByKey(PLAYERATTRIB_FIELDING, database->GetTeamPlayer(teamID, i));
    total /= count;
    return CLAMP(total, 0.0f, 1.0f);
}

// The fielding a second time: a slip of EA's, since the overall average counts it twice and leaves the
// pitching out.
float DatabaseLookupMainRowIndex::ReadFieldingAverageAgain(unsigned int row)
{
    cDatabaseTableManager* database = lbl_8061930C;
    char name[24];
    unsigned int teamID = HashTableKey(ReadText(TEAMTEXT_ID, row, name));
    float total = 0.0f;
    int players = database->CountTeamPlayers(teamID);
    unsigned int count = players;
    for (unsigned int i = 0; i < players; ++i)
        total += database->GetAuxiliaryNormalizedFieldByKey(PLAYERATTRIB_FIELDING, database->GetTeamPlayer(teamID, i));
    total /= count;
    return CLAMP(total, 0.0f, 1.0f);
}

// How well the club runs the bases.
float DatabaseLookupMainRowIndex::ReadBaserunningAverage(unsigned int row)
{
    cDatabaseTableManager* database = lbl_8061930C;
    char name[24];
    unsigned int teamID = HashTableKey(ReadText(TEAMTEXT_ID, row, name));
    float total = 0.0f;
    int players = database->CountTeamPlayers(teamID);
    unsigned int count = players;
    for (unsigned int i = 0; i < players; ++i) {
        total += database->GetAuxiliaryNormalizedFieldByKey(PLAYERATTRIB_BASERUNNING,
                                                            database->GetTeamPlayer(teamID, i));
    }
    total /= count;
    return CLAMP(total, 0.0f, 1.0f);
}

// The four averages together.
float DatabaseLookupMainRowIndex::ReadOverallAverage(unsigned int row)
{
    float average = (ReadHittingAverage(row) + ReadFieldingAverage(row) + ReadFieldingAverageAgain(row)
                     + ReadBaserunningAverage(row)) / 4.0f;
    return average;
}

// Caps the unsigned value to the destination bit width before storing it.
void DatabaseLookupMainRowIndex::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = (unsigned int)value > 15 ? 15 : value;
        break;
    case 1:
        mRows[row].mField1 = (unsigned int)value > 31 ? 31 : value;
        break;
    case 2:
        mRows[row].mField2 = (unsigned int)value > 127 ? 127 : value;
        break;
    case 3:
        mRows[row].mField3 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 4:
        mRows[row].mField4 = (unsigned int)value > 1 ? 1 : value;
        break;
    case 5:
        mRows[row].mField5 = (unsigned int)value > 15 ? 15 : value;
        break;
    case 6:
        mRows[row].mField6 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 7:
        mRows[row].mField7 = (unsigned int)value > 15 ? 15 : value;
        break;
    case 8:
        mRows[row].mField8 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 9:
        mRows[row].mField9 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 10:
        mRows[row].mField10 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 11:
        mRows[row].mField11 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 12:
        mRows[row].mField12 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 13:
        mRows[row].mField13 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 14:
        mRows[row].mField14 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 15:
        mRows[row].mField15 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 16:
        mRows[row].mField16 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 17:
        mRows[row].mField17 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 18:
        mRows[row].mField18 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 19:
        mRows[row].mField19 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 20:
        mRows[row].mField20 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 21:
        mRows[row].mField21 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 22:
        mRows[row].mField22 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 23:
        mRows[row].mField23 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 24:
        mRows[row].mField24 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 25:
        mRows[row].mField25 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 26:
        mRows[row].mField26 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 27:
        mRows[row].mField27 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 28:
        mRows[row].mField28 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 29:
        mRows[row].mField29 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 30:
        mRows[row].mField30 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 31:
        mRows[row].mField31 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 32:
        mRows[row].mField32 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 33:
        mRows[row].mField33 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 34:
        mRows[row].mField34 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 35:
        mRows[row].mField35 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 36:
        mRows[row].mField36 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 37:
        mRows[row].mField37 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 38:
        mRows[row].mField38 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 39:
        mRows[row].mField39 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 40:
        mRows[row].mField40 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 41:
        mRows[row].mField41 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 42:
        mRows[row].mField42 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 43:
        mRows[row].mField43 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 44:
        mRows[row].mField44 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 45:
        mRows[row].mField45 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 46:
        mRows[row].mField46 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 47:
        mRows[row].mField47 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 48:
        mRows[row].mField48 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 49:
        mRows[row].mField49 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 50:
        mRows[row].mField50 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 51:
        mRows[row].mField51 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 52:
        mRows[row].mField52 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 53:
        mRows[row].mField53 = (unsigned int)value > 3 ? 3 : value;
        break;
    case 54:
        mRows[row].mField54 = (unsigned int)value > 7 ? 7 : value;
        break;
    case 55:
        mRows[row].mField55 = (unsigned int)value > 7 ? 7 : value;
        break;
    }
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseLookupMainRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupTailRowIndex::DatabaseLookupTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey(lbl_805B3B4C);
}

// Releases the owned 4-byte backing rows before the base destructor runs.
DatabaseLookupTailRowIndex::~DatabaseLookupTailRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Zeroes the 4-byte row when its array slot is allocated.
void DatabaseLookupTailRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Returns the default zero upper bound.
int DatabaseLookupTailRowIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default zero lower bound.
int DatabaseLookupTailRowIndex::GetFieldMinimum(int)
{
    return 0;
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseLookupTailRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedByteRowIndex::DatabaseExtendedByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 4-byte backing rows before the base destructor runs.
DatabaseExtendedByteRowIndex::~DatabaseExtendedByteRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// This query reports zero for every selector. Packed writes use their own field limits.
int DatabaseExtendedByteRowIndex::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    }
    return value;
}

// All integer fields in this row schema have a zero lower bound.
int DatabaseExtendedByteRowIndex::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    }
    return value;
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseExtendedByteRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Supplies the empty default in the caller's text output.
char* DatabaseExtendedByteRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// This index has no writable text columns.
void DatabaseExtendedByteRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Clears the four-byte record of an allocated extended row.
void DatabaseExtendedByteRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedRow12Index::DatabaseExtendedRow12Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3B4C);
}

// Releases the owned 12-byte backing rows before the base destructor runs.
DatabaseExtendedRow12Index::~DatabaseExtendedRow12Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Zeroes the 12-byte row when its array slot is allocated.
void DatabaseExtendedRow12Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// This query reports zero for every selector. Packed writes use their own field limits.
int DatabaseExtendedRow12Index::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    }
    return value;
}

// All integer fields in this row schema have a zero lower bound.
int DatabaseExtendedRow12Index::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    case 7:
        value = 0;
        break;
    case 8:
        value = 0;
        break;
    case 9:
        value = 0;
        break;
    case 10:
        value = 0;
        break;
    case 11:
        value = 0;
        break;
    }
    return value;
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseExtendedRow12Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Supplies the empty default in the caller's text output.
char* DatabaseExtendedRow12Index::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// This index has no writable text columns.
void DatabaseExtendedRow12Index::WriteText(int, unsigned int, const char*, int)
{
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedPackedRowIndex::DatabaseExtendedPackedRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B40B8);
}

// Releases the owned 4-byte backing rows before the base destructor runs.
DatabaseExtendedPackedRowIndex::~DatabaseExtendedPackedRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Zeroes the 4-byte row when its array slot is allocated.
void DatabaseExtendedPackedRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Returns the default zero upper bound.
int DatabaseExtendedPackedRowIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default zero lower bound.
int DatabaseExtendedPackedRowIndex::GetFieldMinimum(int)
{
    return 0;
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseExtendedPackedRowIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Supplies the empty default in the caller's text output.
char* DatabaseExtendedPackedRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// This index has no writable text columns.
void DatabaseExtendedPackedRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryTailRow16Index::DatabaseAuxiliaryTailRow16Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805B3B4C, lbl_805B3C54);
}

// Releases the owned 16-byte backing rows before the base destructor runs.
DatabaseAuxiliaryTailRow16Index::~DatabaseAuxiliaryTailRow16Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Zeroes the 16-byte row when its array slot is allocated.
void DatabaseAuxiliaryTailRow16Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// This query reports zero for every selector. Packed writes use their own field limits.
int DatabaseAuxiliaryTailRow16Index::GetFieldMaximum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    }
    return value;
}

// All integer fields in this row schema have a zero lower bound.
int DatabaseAuxiliaryTailRow16Index::GetFieldMinimum(int field)
{
    int value = 0;
    switch ((unsigned int)field) {
    case 0:
        value = 0;
        break;
    case 1:
        value = 0;
        break;
    case 2:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    case 4:
        value = 0;
        break;
    case 5:
        value = 0;
        break;
    case 6:
        value = 0;
        break;
    }
    return value;
}

// Transfers the fixed backing rows after the common index state.
void DatabaseAuxiliaryTailRow16Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, 3250 * sizeof(Row));
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseAuxiliaryTailRow16Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Supplies the empty default in the caller's text output.
char* DatabaseAuxiliaryTailRow16Index::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, lbl_80619308);
}

// This index has no writable text columns.
void DatabaseAuxiliaryTailRow16Index::WriteText(int, unsigned int, const char*, int)
{
}

// Transfers the fallback key and refreshes the checksum while reading the index.
void cDatabaseIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mFallbackKey, sizeof(mFallbackKey));
    if (transfer.GetMode() == 0)
        mChecksum = CalculateChecksum();
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedByteRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedRow12Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedPackedRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseWideRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseCompactRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryTailRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryPairRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryGroupRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the fixed block of 30 backing rows after the common index fields.
void DatabaseRow28Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, 30 * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedSideRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseLookupMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseLookupByteRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Transfers the backing rows after the common index fields.
void DatabaseLookupTailRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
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

extern const char lbl_805B577C[];

// Creates the keyed payload stores on first use.
void DatabasePayloadDescriptor::CreateStorage()
{
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(34, 0, 0, lbl_805B5748, 256);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabasePayloadRowIndex(lbl_805B577C, mState, 34);
    if (!mSecondaryIndex)
        mSecondaryIndex = new ((cMemHeap*)0) DatabaseSecondaryPayloadRowIndex(lbl_805B2CB0, mState, 34);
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

// This descriptor leaves individual rows in place when cleared through this slot.
void DatabasePayloadDescriptor::ClearRow(unsigned int)
{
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

// This descriptor leaves individual rows in place when cleared through this slot.
void DatabaseLookupDescriptor::ClearRow(unsigned int)
{
}

extern const char lbl_805B5784[];
extern const char lbl_805B5790[];
extern const char lbl_805B579C[];

// Allocates missing members of the lookup descriptor.
void DatabaseLookupDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 126;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, lbl_805B5748, 455);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseLookupMainRowIndex(lbl_805B5784, mState, rowCapacity);
    if (!mIndexedRows)
        mIndexedRows = new ((cMemHeap*)0) DatabaseIndexedRowStore(lbl_805B5790, mState, rowCapacity);
    if (!mPairIndexes[0])
        mPairIndexes[0] = new ((cMemHeap*)0) DatabaseLookupByteRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mPairIndexes[1])
        mPairIndexes[1] = new ((cMemHeap*)0) DatabaseLookupByteRowIndex(lbl_805B579C, mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseLookupTailRowIndex(lbl_805B2CB0, mState, rowCapacity);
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

extern "C" void fn_8053BEC8(DatabaseIndexedRowStore* store);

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

// Swaps the paired lookup indexes and clears the rows in the new secondary slot.
void DatabaseLookupDescriptor::PrepareSecondaryRows()
{
    char savedName[16];
    cDatabaseIndex* primary = mPairIndexes[0];
    mPairIndexes[0] = mPairIndexes[1];
    mPairIndexes[1] = primary;
    mPairIndexes[0]->GetSourceName(savedName);
    mPairIndexes[1]->SetSourceName(savedName);
    mPairIndexes[0]->SetSourceName(lbl_805B2CB0);
    ClearSecondaryRows();
}

// Clears the second paired index without changing the other lookup stores.
void DatabaseLookupDescriptor::ClearSecondaryRows()
{
    mPairIndexes[1]->ClearRows();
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
    mGroups[0].mIndex->SetSourceName(lbl_805B2CB0);
    mGroups[0].mSubindexes[1]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[1]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[1]->SetSourceName(lbl_805B2CB0);
    mGroups[0].mSubindexes[0]->GetSourceName(sourceName);
    mGroups[1].mSubindexes[0]->SetSourceName(sourceName);
    mGroups[0].mSubindexes[0]->SetSourceName(lbl_805B2CB0);
    mSlots[0]->GetSourceName(sourceName);
    mSlots[1]->SetSourceName(sourceName);
    mSlots[0]->SetSourceName(lbl_805B2CB0);
    ClearSecondaryRows();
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

extern const char lbl_805B57A8[];
extern const char lbl_805B57B4[];
extern const char lbl_805B57C4[];
extern const char lbl_805B57D4[];
extern const char lbl_805B57E0[];
extern const char lbl_805B57F0[];
extern const char lbl_805B5800[];
extern const char lbl_805B580C[];
extern const char lbl_805B581C[];

// Allocates each missing auxiliary store at the shared row capacity.
void DatabaseAuxiliaryDescriptor::CreateStorage()
{
    const unsigned int rowCapacity = 0xCB2;
    if (!mState)
        mState = new ((cMemHeap*)0) cHashTable(rowCapacity, 0, 0, lbl_805B5748, 2573);
    if (!mIndex)
        mIndex = new ((cMemHeap*)0) DatabaseExtendedMainRowIndex(lbl_805B57A8, mState, rowCapacity);
    if (!mSecondaryIndexes[0])
        mSecondaryIndexes[0] = new ((cMemHeap*)0) DatabaseExtendedSideRowIndex(lbl_805B57B4, mState, rowCapacity);
    if (!mSecondaryIndexes[1])
        mSecondaryIndexes[1] = new ((cMemHeap*)0) DatabaseExtendedSideRowIndex(lbl_805B57C4, mState, rowCapacity);
    if (!mGroups[0].mIndex)
        mGroups[0].mIndex = new ((cMemHeap*)0) DatabaseExtendedByteRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[1].mIndex)
        mGroups[1].mIndex = new ((cMemHeap*)0) DatabaseExtendedByteRowIndex(lbl_805B57D4, mState, rowCapacity);
    if (!mGroups[0].mSubindexes[0])
        mGroups[0].mSubindexes[0] = new ((cMemHeap*)0) DatabaseExtendedRow12Index(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[0].mSubindexes[1])
        mGroups[0].mSubindexes[1] = new ((cMemHeap*)0) DatabaseExtendedRow12Index(lbl_805B2CB0, mState, rowCapacity);
    if (!mGroups[1].mSubindexes[0])
        mGroups[1].mSubindexes[0] = new ((cMemHeap*)0) DatabaseExtendedRow12Index(lbl_805B57E0, mState, rowCapacity);
    if (!mGroups[1].mSubindexes[1])
        mGroups[1].mSubindexes[1] = new ((cMemHeap*)0) DatabaseExtendedRow12Index(lbl_805B57F0, mState, rowCapacity);
    if (!mSlots[0])
        mSlots[0] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex(lbl_805B2CB0, mState, rowCapacity);
    if (!mSlots[1])
        mSlots[1] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex(lbl_805B5800, mState, rowCapacity);
    if (!mSlots[2])
        mSlots[2] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex(lbl_805B580C, mState, rowCapacity);
    if (!mSlots[3])
        mSlots[3] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex(lbl_805B580C, mState, rowCapacity);
    if (!mSlots[4])
        mSlots[4] = new ((cMemHeap*)0) DatabaseExtendedPackedRowIndex(lbl_805B580C, mState, rowCapacity);
    if (!mTailIndex)
        mTailIndex = new ((cMemHeap*)0) DatabaseAuxiliaryTailRow16Index(lbl_805B581C, mState, rowCapacity);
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

// Reads either byte column or one of the packed columns.
int DatabaseExtendedByteRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        }
    }
    return value;
}

// Reads one of the twelve packed columns. An unavailable value returns zero.
int DatabaseExtendedRow12Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        case 7:
            value = mRows[row].mField7;
            break;
        case 8:
            value = mRows[row].mField8;
            break;
        case 9:
            value = mRows[row].mField9;
            break;
        case 10:
            value = mRows[row].mField10;
            break;
        case 11:
            value = mRows[row].mField11;
            break;
        }
    }
    return value;
}

// Reads the seven packed columns, with zero for an unavailable row or column.
int DatabaseAuxiliaryTailRow16Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        case 3:
            value = mRows[row].mField3;
            break;
        case 4:
            value = mRows[row].mField4;
            break;
        case 5:
            value = mRows[row].mField5;
            break;
        case 6:
            value = mRows[row].mField6;
            break;
        }
    }
    return value;
}

// Reads one of the three fields in the packed record.
int DatabaseExtendedPackedRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        case 2:
            value = mRows[row].mField2;
            break;
        }
    }
    return value;
}

// Reads either unsigned halfword, with zero for an unavailable row or column.
int DatabaseLookupTailRowIndex::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mField0;
            break;
        case 1:
            value = mRows[row].mField1;
            break;
        }
    }
    return value;
}

extern float (DatabaseExtendedByteRowIndex::* const lbl_805B63D8[1])(unsigned int);
extern float (DatabaseExtendedRow12Index::* const lbl_805B63E0[8])(unsigned int);
extern float (DatabaseAuxiliaryTailRow16Index::* const lbl_805B6420[1])(unsigned int);
extern float (DatabaseExtendedPackedRowIndex::* const lbl_805B6B50[2])(unsigned int);
extern float (DatabaseAuxiliaryTailRowIndex::* const lbl_805B6BD0[1])(unsigned int);
extern float (DatabaseAuxiliaryGroupRowIndex::* const lbl_805B6C18[7])(unsigned int);
extern float (DatabaseLookupTailRowIndex::* const lbl_805B6E18[1])(unsigned int);

// Returns column 1 as a fraction of columns 1 and 2, with zero for a nonpositive sum.
float DatabaseExtendedByteRowIndex::ReadIntegerColumn1Share(unsigned int row)
{
    float first = ReadInt(1, row);
    float total = first + (float)ReadInt(2, row);
    float ratio = 0.0f;
    if (total > 0.0f)
        ratio = first / total;
    return ratio;
}

// Reads a floating column using its registered row accessor.
float DatabaseExtendedByteRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B63D8[field])(row);
    return value;
}

// Adds the four selected integer columns as floating-point values.
float DatabaseExtendedRow12Index::SumIntegerColumns2340(unsigned int row)
{
    int column2 = ReadInt(2, row);
    int column3 = ReadInt(3, row);
    int column4 = ReadInt(4, row);
    int column0 = ReadInt(0, row);
    float sum = (float)column2 + (float)column3 + (float)column4 + (float)column0;
    return sum;
}

// Returns the nonnegative remainder after subtracting columns 6, 10, 8 and 9 from column 11.
float DatabaseExtendedRow12Index::ReadRemainingIntegerColumn11(unsigned int row)
{
    int total = ReadInt(11, row);
    int column6 = ReadInt(6, row);
    int column10 = ReadInt(10, row);
    int column8 = ReadInt(8, row);
    int column9 = ReadInt(9, row);
    float remainder = (float)total - (float)(column6 + column10 + column8 + column9);
    if (remainder < 0.0f)
        remainder = 0.0f;
    return remainder;
}

// Divides the four-column sum by the remaining column count when it is positive.
float DatabaseExtendedRow12Index::ReadSummedColumnRate(unsigned int row)
{
    float sum = SumIntegerColumns2340(row);
    float remaining = ReadRemainingIntegerColumn11(row);
    float ratio = 0.0f;
    if (remaining > 0.0f)
        ratio = sum / remaining;
    return ratio;
}

// Returns the fraction of the combined count, rounded to three decimal places.
float DatabaseExtendedRow12Index::ReadCombinedColumnRate(unsigned int row)
{
    float sum = SumIntegerColumns2340(row);
    float column6 = ReadInt(6, row);
    float column10 = ReadInt(10, row);
    float remaining = ReadRemainingIntegerColumn11(row);
    float column8 = ReadInt(8, row);
    float result = 0.0f;
    float count = remaining + column6 + column10 + column8;
    if (count > 0.0f) {
        result = (sum + column6 + column10) / count;
        int scaled = (int)(result * 10000.0f);
        if (scaled % 10 > 4)
            scaled += 10;
        scaled /= 10;
        result = (float)scaled * 0.001f;
    }
    return result;
}

// Weights four stored integer columns by one, two, three and four, respectively.
float DatabaseExtendedRow12Index::ReadWeightedIntegerColumnSum(unsigned int row)
{
    float column2 = ReadInt(2, row);
    float column3 = ReadInt(3, row);
    float column4 = ReadInt(4, row);
    float column0 = ReadInt(0, row);
    float weighted = column2 + column3 * 2.0f + column4 * 3.0f + column0 * 4.0f;
    return weighted;
}

// Divides the weighted sum by the positive remaining count and rounds to three decimal places.
float DatabaseExtendedRow12Index::ReadWeightedColumnRate(unsigned int row)
{
    float weighted = ReadWeightedIntegerColumnSum(row);
    float remaining = ReadRemainingIntegerColumn11(row);
    float result = 0.0f;
    if (remaining > 0.0f) {
        result = weighted / remaining;
        int scaled = (int)(result * 10000.0f);
        if (scaled % 10 > 4)
            scaled += 10;
        scaled /= 10;
        result = (float)scaled * 0.001f;
    }
    return result;
}

// Adds the two rates after each has been rounded.
float DatabaseExtendedRow12Index::SumRoundedColumnRates(unsigned int row)
{
    float total = ReadCombinedColumnRate(row) + ReadWeightedColumnRate(row);
    return total;
}

// Returns the sum of integer columns 6 and 10 as a floating-point value.
float DatabaseExtendedRow12Index::SumIntegerColumns6And10(unsigned int row)
{
    float column6 = ReadInt(6, row);
    float column10 = ReadInt(10, row);
    return column6 + column10;
}

// Reads a floating column using its registered row accessor.
float DatabaseExtendedRow12Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B63E0[field])(row);
    return value;
}

// Divides column 2 by column 1, using zero when column 1 is zero.
float DatabaseAuxiliaryTailRow16Index::ReadIntegerColumn2PerColumn1(unsigned int row)
{
    float divisor = ReadInt(1, row);
    float numerator = ReadInt(2, row);
    float ratio = divisor != 0.0f ? numerator / divisor : 0.0f;
    return ratio;
}

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryTailRow16Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6420[field])(row);
    return value;
}

// Adds the three stored integer columns as floating-point values.
float DatabaseExtendedPackedRowIndex::SumIntegerColumns021(unsigned int row)
{
    float column0 = ReadInt(0, row);
    float column2 = ReadInt(2, row);
    float column1 = ReadInt(1, row);
    float total = column0 + column2 + column1;
    return total;
}

// Returns the share of the total in columns 0 and 2, with zero for a nonpositive total.
float DatabaseExtendedPackedRowIndex::ReadIntegerColumn02Share(unsigned int row)
{
    float column0 = ReadInt(0, row);
    float column2 = ReadInt(2, row);
    float column1 = ReadInt(1, row);
    float total = column0 + column2 + column1;
    float ratio = 0.0f;
    if (total > 0.0f)
        ratio = (column0 + column2) / total;
    return ratio;
}

// Reads a floating column using its registered row accessor.
float DatabaseExtendedPackedRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6B50[field])(row);
    return value;
}

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryTailRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6BD0[field])(row);
    return value;
}

// Returns nine times column 1 over the weighted sum of columns 7 and 8.
float DatabaseAuxiliaryTailRowIndex::ReadScaledColumn1Rate(unsigned int row)
{
    float column1 = ReadInt(1, row);
    int column7 = ReadInt(7, row);
    int column8 = ReadInt(8, row);
    float total = (float)column7 + (float)column8 * (1.0f / 3.0f);
    float rate = total != 0.0f ? (column1 * 9.0f) / total : 0.0f;
    return rate;
}

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryGroupRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6C18[field])(row);
    return value;
}

// Returns the sum of columns 4 through 7 as a float.
float DatabaseAuxiliaryGroupRowIndex::SumIntegerColumns4567(unsigned int row)
{
    int column4 = ReadInt(4, row);
    int column5 = ReadInt(5, row);
    int column6 = ReadInt(6, row);
    int column7 = ReadInt(7, row);
    float total = column4 + column5 + column6 + column7;
    return total;
}

// Applies weights of one through four to columns 4 through 7.
float DatabaseAuxiliaryGroupRowIndex::SumWeightedIntegerColumns4567(unsigned int row)
{
    float column4 = ReadInt(4, row);
    float column5 = ReadInt(5, row);
    float column6 = ReadInt(6, row);
    float column7 = ReadInt(7, row);
    float total = column4 + column5 * 2.0f + column6 * 3.0f + column7 * 4.0f;
    return total;
}

// Divides the unweighted column sum by the positive difference.
float DatabaseAuxiliaryGroupRowIndex::ReadColumnSumRate(unsigned int row)
{
    float total = SumIntegerColumns4567(row);
    float difference = ReadNonnegativeColumnDifference(row);
    float rate = 0.0f;
    if (difference > 0.0f)
        rate = total / difference;
    return rate;
}

// Adds columns 0 and 3 to both terms. Column 8 contributes only to the denominator.
float DatabaseAuxiliaryGroupRowIndex::ReadCombinedColumnRate(unsigned int row)
{
    float total = SumIntegerColumns4567(row);
    float column0 = ReadInt(0, row);
    float column3 = ReadInt(3, row);
    float column8 = ReadInt(8, row);
    float difference = ReadNonnegativeColumnDifference(row);
    float denominator = difference + column0 + column3 + column8;
    float rate = 0.0f;
    if (denominator > 0.0f)
        rate = (total + column0 + column3) / denominator;
    return rate;
}

// Divides the weighted column sum by the positive difference.
float DatabaseAuxiliaryGroupRowIndex::ReadWeightedColumnRate(unsigned int row)
{
    float total = SumWeightedIntegerColumns4567(row);
    float difference = ReadNonnegativeColumnDifference(row);
    float rate = 0.0f;
    if (difference > 0.0f)
        rate = total / difference;
    return rate;
}

// Adds the combined-column rate and weighted-column rate.
float DatabaseAuxiliaryGroupRowIndex::SumCombinedAndWeightedColumnRates(unsigned int row)
{
    float combined = ReadCombinedColumnRate(row);
    float weighted = ReadWeightedColumnRate(row);
    float total = combined + weighted;
    return total;
}

// Subtracts four integer columns from column 10 and floors the float result at zero.
float DatabaseAuxiliaryGroupRowIndex::ReadNonnegativeColumnDifference(unsigned int row)
{
    int column10 = ReadInt(10, row);
    int column0 = ReadInt(0, row);
    int column3 = ReadInt(3, row);
    int column8 = ReadInt(8, row);
    int column9 = ReadInt(9, row);
    float difference = (float)column10 - (float)(column0 + column3 + column8 + column9);
    if (difference < 0.0f)
        difference = 0.0f;
    return difference;
}

// Reads a floating column using its registered row accessor.
float DatabaseLookupTailRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*lbl_805B6E18[field])(row);
}

// Returns column 0 as a fraction of both columns, with zero for a nonpositive total.
float DatabaseLookupTailRowIndex::ReadIntegerColumn0Share(unsigned int row)
{
    float first = ReadInt(0, row);
    float second = ReadInt(1, row);
    float total = first + second;
    float share = total > 0.0f ? first / total : 0.0f;
    return share;
}

extern float (DatabaseAuxiliaryMainRowIndex::*const lbl_805B6BA8[])(unsigned int);
// While the debug menu sets it, every pitch scores the same.
extern bool gOverridePitchAttributes;
extern float gPitchAttributes;

// Scores a pitch from its ratings, from 0 to 1. A fastball is judged by its speed and its control, any
// other pitch by its movement and its control. The description is never read.
float ScorePitch(int type, float movement, float description, float control, float velocity)
{
    if (gOverridePitchAttributes)
        return gPitchAttributes;

    float score = 0.0f;
    if (type == PITCHTYPE_FASTBALL)
        score = (control + velocity) * 0.5f + velocity - 0.93f;
    else
        score = (control + movement) * 0.5f + 0.04f;
    score = CLAMP(score, 0.0f, 1.0f);
    return score;
}

// How good the pitcher's fastball is. Every pitcher has one. This and the four below pass 0 for the
// description, although the table has a column with it for every pitch.
float DatabaseAuxiliaryMainRowIndex::ReadFastballScore(unsigned int row)
{
    float movement = ReadNormalizedDatabaseField(this, PITCHATTRIB_FASTBALL_MOVEMENT, row);
    const float description = 0.0f;
    float control = ReadNormalizedDatabaseField(this, PITCHATTRIB_FASTBALL_CONTROL, row);
    float velocity = ReadNormalizedDatabaseField(this, PITCHATTRIB_FASTBALL_VELOCITY, row);
    float score = ScorePitch(PITCHTYPE_FASTBALL, movement, description, control, velocity);
    return score;
}

// How good the pitcher's second pitch is, or 0 without one.
float DatabaseAuxiliaryMainRowIndex::ReadPitch2Score(unsigned int row)
{
    int type = ReadInt(PITCHATTRIB_PITCH2_TYPE, row);
    float score = 0.0f;
    if (type) {
        float movement = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH2_MOVEMENT, row);
        const float description = 0.0f;
        float control = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH2_CONTROL, row);
        float velocity = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH2_VELOCITY, row);
        score = ScorePitch(type, movement, description, control, velocity);
    }
    return score;
}

// How good the pitcher's third pitch is, or 0 without one.
float DatabaseAuxiliaryMainRowIndex::ReadPitch3Score(unsigned int row)
{
    int type = ReadInt(PITCHATTRIB_PITCH3_TYPE, row);
    float score = 0.0f;
    if (type) {
        float movement = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH3_MOVEMENT, row);
        const float description = 0.0f;
        float control = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH3_CONTROL, row);
        float velocity = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH3_VELOCITY, row);
        score = ScorePitch(type, movement, description, control, velocity);
    }
    return score;
}

// How good the pitcher's fourth pitch is, or 0 without one.
float DatabaseAuxiliaryMainRowIndex::ReadPitch4Score(unsigned int row)
{
    int type = ReadInt(PITCHATTRIB_PITCH4_TYPE, row);
    float score = 0.0f;
    if (type) {
        float movement = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH4_MOVEMENT, row);
        const float description = 0.0f;
        float control = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH4_CONTROL, row);
        float velocity = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH4_VELOCITY, row);
        score = ScorePitch(type, movement, description, control, velocity);
    }
    return score;
}

// How good the pitcher's fifth pitch is, or 0 without one.
float DatabaseAuxiliaryMainRowIndex::ReadPitch5Score(unsigned int row)
{
    int type = ReadInt(PITCHATTRIB_PITCH5_TYPE, row);
    float score = 0.0f;
    if (type) {
        float movement = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH5_MOVEMENT, row);
        const float description = 0.0f;
        float control = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH5_CONTROL, row);
        float velocity = ReadNormalizedDatabaseField(this, PITCHATTRIB_PITCH5_VELOCITY, row);
        score = ScorePitch(type, movement, description, control, velocity);
    }
    return score;
}

// The month that the player was born in.
float DatabaseExtendedMainRowIndex::ReadBirthMonth(unsigned int row)
{
    int birthday = ReadInt(PLAYERATTRIB_BIRTHDAY, row);
    return GetDayDate(birthday).month;
}

// The year that the player was born in.
float DatabaseExtendedMainRowIndex::ReadBirthYear(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(PLAYERATTRIB_BIRTHDAY, row));
    return date.year;
}

// The day of that month.
float DatabaseExtendedMainRowIndex::ReadBirthDay(unsigned int row)
{
    PackedCalendarDate date = GetDayDate(ReadInt(PLAYERATTRIB_BIRTHDAY, row));
    return date.day;
}

// What the player is paid, in dollars.
float DatabaseExtendedMainRowIndex::ReadSalary(unsigned int row)
{
    int level = ReadInt(PLAYERATTRIB_SALARY, row);
    float salary = lbl_8061930C->GetSalary(level);
    return salary;
}

extern float (DatabaseExtendedMainRowIndex::*const lbl_805B6C50[])(unsigned int);

// Uses the registered auxiliary-row reader for the selected floating column.
float DatabaseAuxiliaryMainRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6BA8[field])(row);
    return value;
}

// Uses the registered extended-row reader for the selected floating column.
float DatabaseExtendedMainRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_805B6C50[field])(row);
    return value;
}

// This index has no floating columns.
float DatabaseRow28Index::ReadFloat(int, unsigned int)
{
    return 0.0f;
}

// The roster place of the player at a position in a lineup, or 0xFF for none.
unsigned char cDatabaseTableManager::GetFielderIndex(unsigned int teamID, unsigned int lineup,
                                                     unsigned int position) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mSections[lineup].mIndexes[position];
}

// Puts a player at a position in one of a team's four lineups, or nobody for 0.
void cDatabaseTableManager::SetFielder(unsigned int teamID, unsigned int lineup, unsigned int position,
                                       unsigned int playerID)
{
    DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].SetFielder(lineup, position, playerID);
}

// The place in the rotation of the next starter.
unsigned int cDatabaseTableManager::GetRotationPlace(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mRotation.mPosition;
}

// How many players are on the roster of a team.
unsigned char cDatabaseTableManager::CountTeamPlayers(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return static_cast<unsigned char>(rows->mRows[index].mPlayers.GetCount());
}

// How many long relievers a team has.
int cDatabaseTableManager::CountLongRelievers(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mLists[RELIEF_LONG].GetCount();
}

// How many middle relievers a team has.
int cDatabaseTableManager::CountMiddleRelievers(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mLists[RELIEF_MIDDLE].GetCount();
}

// How many setup men a team has.
int cDatabaseTableManager::CountSetupMen(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mLists[RELIEF_SETUP].GetCount();
}

// How many closers a team has.
int cDatabaseTableManager::CountClosers(unsigned int teamID) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mLists[RELIEF_CLOSER].GetCount();
}

// Sets the position of the player who bats at a place in a lineup.
void cDatabaseTableManager::SetBatterPosition(unsigned int teamID, unsigned int lineup, unsigned int spot,
                                              unsigned int position)
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    rows->mRows[index].mSections[lineup].mMappings[spot] = position;
}

// The position of the player who bats at a place in a lineup.
unsigned int cDatabaseTableManager::GetBatterPosition(unsigned int teamID, unsigned int lineup, unsigned int spot) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mSections[lineup].mMappings[spot];
}

// One of the three players that a team can offer to others, or 0 for none.
unsigned int cDatabaseTableManager::GetTradeBlockPlayer(unsigned int teamID, unsigned int place) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mTailWords[place];
}

// The player at a place in a disabled list, or 0 for none.
unsigned int cDatabaseTableManager::GetDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int place) const
{
    const DatabaseIndexedRowStore* rows = mKeyLookupTable.mIndexedRows;
    int index = rows->FindRowIndex(teamID);
    return rows->mRows[index].mPairs[list][place].mFirst;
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

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable0SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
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

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable1SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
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

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable2SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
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

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable3SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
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

// Transfers the lookup and then the compact rows through the same cursor.
void DatabaseTable4SecondaryDescriptor::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 0 && !transfer.GetSkipCopy())
        ClearRows();
    mState->Transfer(cursor, transfer);
    mIndex->Transfer(cursor, transfer);
}

// Encodes the primary row's calendar year and codes in the compact record.
extern "C" DatabaseCompactIndexRow* PackDatabaseTable0Row(DatabaseCompactIndexRow* destination,
                                                          const DatabaseWideRowIndex::Row* source)
{
    const unsigned short baseYear = GetDayDate(1).year;
    const unsigned short rowYear = GetDayDate(source->mBirthday).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mSalary;
    destination->mFields.mSecondCode = source->mContractLength;
    return destination;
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
DatabaseCompactIndexRow* DatabaseTable0SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseCompactIndexRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable1StorageRow* DatabaseTable1SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable1StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable2StorageRow* DatabaseTable2SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable2StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable3StorageRow* DatabaseTable3SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable3StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// Inserts the key and copies the supplied compact record into its row.
DatabaseTable4StorageRow* DatabaseTable4SecondaryDescriptor::InsertRow(unsigned int key, const DatabaseTable4StorageRow& source)
{
    InsertKey(key);
    int row = FindFirstValue(key);
    return &mIndex->GetRow(row)->CopyFrom(source);
}

// What an attachment holds: a player's year of batting or of pitching with one club.
enum { ATTACHMENT_BATTING = 1, ATTACHMENT_PITCHING = 2 };

// Native pool slots link a packed lookup key to a three-word payload.
struct DatabaseTreeAttachment
{
    void Release();

    DatabaseTreeAttachment* mNext;
    unsigned int mKey : 16;
    unsigned int mByteKey : 8;
    unsigned int mKind : 2;
    unsigned int mUnknownState : 2; // Two bits reset when claiming a pool slot.
    unsigned int : 3; // These bits have no established role.
    unsigned int mInUse : 1;
    DatabaseTreeAttachmentPayload mPayload;
};

// The two colours of the nodes. No path from the root has two red nodes in a row.
enum { NODE_BLACK, NODE_RED };

// The native tree uses fixed 24-byte nodes with a separate attachment chain.
struct DatabaseTreeNode
{
    ~DatabaseTreeNode();
    DatabaseTreeAttachment* FindAttachment(int key, int byteKey, int kind) const;
    void ClearAttachments();
    void AppendAttachment(DatabaseTreeAttachment* attachment);
    // The pointer to a child, so that one function can turn the tree both ways.
    DatabaseTreeNode*& LeftLink() { return mLeft; }
    DatabaseTreeNode*& RightLink() { return mRight; }

    DatabaseTreeNode* mParent;
    DatabaseTreeNode* mLeft;
    DatabaseTreeNode* mRight;
    unsigned int mColor : 31;
    unsigned int mInUse : 1;
    int mKey;
    DatabaseTreeAttachment* mAttachments;
};

typedef DatabaseTreeNode*& (DatabaseTreeNode::*DatabaseTreeLink)();

// The native tree constructor initializes the search roots and the inline node pool.
class DatabaseNodeTree
{
public:
    DatabaseNodeTree();
    virtual ~DatabaseNodeTree();
    void AddAttachment(int key, int attachmentKey, int byteKey,
                       DatabaseTreeAttachment* attachment, unsigned int kind);
    DatabaseTreeNode* GetRoot() { return mRoot; }
    DatabaseTreeNode* FindNode(int key);
    void Erase(int key);
    void ReleaseNode(DatabaseTreeNode* node);
    void InsertAttachment(int key, DatabaseTreeAttachment* attachment);
    int ReadAttachment(int key, int attachmentKey, int teamID, DatabaseTreeAttachment* output, int kind);
    void WriteNodes(char*& cursor, DatabaseTreeNode* node, DatabaseBufferTransfer& transfer);
    void ResetStorage();
    void ReadNodes(char*& cursor, int count, DatabaseBufferTransfer& transfer);
    int CountSubtree(const DatabaseTreeNode* node) const;

private:
    DatabaseTreeNode* ClaimNode();
    void Rotate(DatabaseTreeNode* node, DatabaseTreeLink opposite, DatabaseTreeLink direction);
    void FixInsertionSide(DatabaseTreeNode*& node, DatabaseTreeLink inside, DatabaseTreeLink outside);
    void FixInsertion(DatabaseTreeNode*& node);
    void FixRemovalSide(DatabaseTreeNode*& node, DatabaseTreeLink farLink, DatabaseTreeLink nearLink);
    void FixRemoval(DatabaseTreeNode*& node);

    DatabaseTreeNode* mRoot;
    DatabaseTreeNode* mLastFound;
    DatabaseTreeNode mNodes[3750];
    unsigned int mNextNode;
};

extern DatabaseTreeAttachment* lbl_80619324;
extern unsigned int lbl_80619328;
// The end of every branch: its links lead back to itself.
DatabaseTreeNode gEmptyTreeNode = { &gEmptyTreeNode, &gEmptyTreeNode, &gEmptyTreeNode };

// A header: its constant is worked out after the empty node.
#include "common/testhash.h"
extern "C" DatabaseTreeAttachment* ClaimDatabaseTreeAttachment();

// Finds the attachment that matches all three parts of the key.
DatabaseTreeAttachment* DatabaseTreeNode::FindAttachment(int key, int byteKey, int kind) const
{
    DatabaseTreeAttachment* attachment = mAttachments;
    while (attachment) {
        if (attachment->mKey == key && attachment->mByteKey == byteKey && attachment->mKind == kind)
            return attachment;
        attachment = attachment->mNext;
    }
    return 0;
}

// Returns the entire attachment chain to the shared pool.
void DatabaseTreeNode::ClearAttachments()
{
    while (mAttachments) {
        DatabaseTreeAttachment* head = mAttachments;
        mAttachments = head->mNext;
        head->Release();
    }
}

// Makes this attachment slot available for reuse.
void DatabaseTreeAttachment::Release()
{
    mInUse = 0;
}

// Releases a node's attachments before marking the node slot free.
void DatabaseNodeTree::ReleaseNode(DatabaseTreeNode* node)
{
    node->ClearAttachments();
    node->mInUse = 0;
}

// Uses the last successful lookup before traversing the ordered keys.
DatabaseTreeNode* DatabaseNodeTree::FindNode(int key)
{
    if (key == mLastFound->mKey)
        return mLastFound;

    DatabaseTreeNode* node = mRoot;
    while (node != &gEmptyTreeNode) {
        if (key == node->mKey) {
            mLastFound = node;
            break;
        }
        if (key < node->mKey)
            node = node->mLeft;
        else
            node = node->mRight;
    }
    return node;
}

// Counts actual nodes below this root, skipping the shared sentinel.
int DatabaseNodeTree::CountSubtree(const DatabaseTreeNode* node) const
{
    int count = 0;
    if (node->mLeft != &gEmptyTreeNode)
        count = CountSubtree(node->mLeft);
    if (node != &gEmptyTreeNode)
        ++count;
    if (node->mRight != &gEmptyTreeNode)
        count += CountSubtree(node->mRight);
    return count;
}

// Orders attachment keys for the signed short sort.
extern "C" int CompareDatabaseTreeAttachmentKeys(const void* first, const void* second)
{
    short firstKey = *static_cast<const short*>(first);
    short secondKey = *static_cast<const short*>(second);
    if (firstKey > secondKey)
        return 1;
    if (firstKey < secondKey)
        return -1;
    return 0;
}

// Erases the indexed node for this key from the owned tree.
void DatabaseNodeTreeOwner::EraseNode(int key)
{
    mTree->Erase(key);
}

// Resets the owned tree and its shared attachment pool.
void DatabaseNodeTreeOwner::ResetTree()
{
    mTree->ResetStorage();
}

// Releases the attachments when the node slot itself is destroyed.
DatabaseTreeNode::~DatabaseTreeNode()
{
    ClearAttachments();
}

// Erases the remaining nodes before member destruction releases the inline slots.
DatabaseNodeTree::~DatabaseNodeTree()
{
    while (mRoot != &gEmptyTreeNode)
        Erase(mRoot->mKey);
}

// Sets the lookup fields on an attachment before inserting it under the tree key.
void DatabaseNodeTree::AddAttachment(int key, int attachmentKey, int byteKey,
                                    DatabaseTreeAttachment* attachment, unsigned int kind)
{
    attachment->mKey = attachmentKey;
    attachment->mByteKey = byteKey;
    attachment->mNext = 0;
    attachment->mKind = kind;
    InsertAttachment(key, attachment);
}

// Gives an attachment to the node of a key. A new key gets a red node first, as a leaf.
void DatabaseNodeTree::InsertAttachment(int key, DatabaseTreeAttachment* attachment)
{
    DatabaseTreeNode* parent = &gEmptyTreeNode;
    DatabaseTreeNode* place = mRoot;
    DatabaseTreeNode* node = &gEmptyTreeNode;
    if (mLastFound->mKey == key) {
        node = place = mLastFound;
    } else {
        while (place != &gEmptyTreeNode) {
            if (key == place->mKey) {
                node = place;
                break;
            }
            parent = place;
            place = key < place->mKey ? place->mLeft : place->mRight;
        }
        if (node == &gEmptyTreeNode) {
            node = ClaimNode();
            node->mParent = parent;
            node->mLeft = &gEmptyTreeNode;
            node->mRight = &gEmptyTreeNode;
            node->mColor = NODE_RED;
            node->mKey = key;
            node->mAttachments = 0;
        }
    }
    node->AppendAttachment(attachment);
    if (node != place) {
        if (parent != &gEmptyTreeNode) {
            DatabaseTreeNode*& link = key < parent->mKey ? parent->mLeft : parent->mRight;
            link = node;
        } else {
            mRoot = node;
        }
        FixInsertion(node);
    }
    mLastFound = node;
}

// Finds what one key has of a kind with a team. Copies it and gives 1, or clears the copy and gives 0.
int DatabaseNodeTree::ReadAttachment(int key, int attachmentKey, int teamID, DatabaseTreeAttachment* output,
                                     int kind)
{
    do {
        DatabaseTreeNode* node = FindNode(key);
        if (node == &gEmptyTreeNode)
            break;
        DatabaseTreeAttachment* attachment =
            node->FindAttachment(attachmentKey, (unsigned char)lbl_8061930C->GetTeamRow(teamID), kind);
        if (!attachment)
            break;
        *output = *attachment;
        return 1;
    } while (0);
    memset(output, 0, sizeof(*output));
    return 0;
}

// Copies the payload of the attachment tagged kind one.
int DatabaseNodeTreeOwner::ReadAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = mTree->ReadAttachment(key, attachmentKey, relatedKey, &attachment, ATTACHMENT_BATTING);
    output = attachment.mPayload;
    return found;
}

// Copies the payload of the attachment tagged kind two.
int DatabaseNodeTreeOwner::ReadAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = mTree->ReadAttachment(key, attachmentKey, relatedKey, &attachment, ATTACHMENT_PITCHING);
    output = attachment.mPayload;
    return found;
}

// Allocates the attachment pool and constructs the tree that uses it.
DatabaseNodeTreeOwner::DatabaseNodeTreeOwner()
{
    lbl_80619324 = static_cast<DatabaseTreeAttachment*>(
        ::operator new[](0x5000 * sizeof(DatabaseTreeAttachment), 0));
    mTree = new ((cMemHeap*)0) DatabaseNodeTree;
}

// Tears down the tree before releasing its shared attachment pool.
DatabaseNodeTreeOwner::~DatabaseNodeTreeOwner()
{
    if (mTree) {
        delete mTree;
        mTree = 0;
    }
    if (lbl_80619324) {
        ::operator delete(lbl_80619324);
        lbl_80619324 = 0;
    }
}

// Starts the tree at its shared sentinel and initializes both slot pools.
DatabaseNodeTree::DatabaseNodeTree()
{
    mLastFound = mRoot = &gEmptyTreeNode;
    mNextNode = 0;
    ResetStorage();
}

// Counts the head and consecutive live links, then prunes the oldest to make room.
void DatabaseTreeNode::AppendAttachment(DatabaseTreeAttachment* attachment)
{
    if (mAttachments) {
        DatabaseTreeAttachment* tail = mAttachments;
        int count = 1;
        while (tail->mNext && tail->mNext->mInUse) {
            tail = tail->mNext;
            ++count;
        }
        while (count > 5) {
            DatabaseTreeAttachment* head = mAttachments;
            mAttachments = head->mNext;
            if (head == tail)
                tail = 0;
            --count;
            head->Release();
        }
        if (tail) {
            tail->mNext = attachment;
            attachment->mNext = 0;
        } else {
            mAttachments = attachment;
            attachment->mNext = 0;
        }
    } else {
        mAttachments = attachment;
    }
}

// Clears both pools and restores the empty-tree sentinel.
void DatabaseNodeTree::ResetStorage()
{
    memset(lbl_80619324, 0, sizeof(*lbl_80619324) * 0x5000);
    lbl_80619328 = 0;
    memset(mNodes, 0, sizeof(mNodes));
    mNextNode = 0;
    mLastFound = mRoot = &gEmptyTreeNode;
}

// Writes keys in tree order, each followed by its attachment count and records.
void DatabaseNodeTree::WriteNodes(char*& cursor, DatabaseTreeNode* node, DatabaseBufferTransfer& transfer)
{
    if (node->mLeft != &gEmptyTreeNode)
        WriteNodes(cursor, node->mLeft, transfer);

    if (node != &gEmptyTreeNode) {
        unsigned char count = 0;
        DatabaseTreeAttachment* attachment = node->mAttachments;
        while (attachment) {
            ++count;
            attachment = attachment->mNext;
        }

        attachment = node->mAttachments;
        transfer.TransferBytes(cursor, &node->mKey, sizeof(node->mKey));
        transfer.TransferBytes(cursor, &count, sizeof(count));
        while (attachment) {
            transfer.TransferBytes(cursor, attachment, sizeof(*attachment));
            attachment = attachment->mNext;
        }
    }

    if (node->mRight != &gEmptyTreeNode)
        WriteNodes(cursor, node->mRight, transfer);
}

// Reads a raw span and advances the database cursor past it.
extern "C" void ReadDatabaseCursorBytes(cDatabaseTableManager*, char*& cursor, void* bytes, unsigned int width)
{
    memcpy(bytes, cursor, width);
    cursor += width;
}

// Reads each stored node key and its attachment records.
void DatabaseNodeTree::ReadNodes(char*& cursor, int count, DatabaseBufferTransfer& transfer)
{
    for (int i = 0; i < count; ++i) {
        SYNCTASK_run(0);
        int key;
        transfer.TransferBytes(cursor, &key, sizeof(key));
        unsigned char attachmentCount;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &attachmentCount, sizeof(attachmentCount));
        for (int j = 0; j < attachmentCount; ++j) {
            DatabaseTreeAttachment* entry = ClaimDatabaseTreeAttachment();
            transfer.TransferBytes(cursor, entry, sizeof(*entry));
            if (!transfer.GetSkipCopy()) {
                entry->mNext = 0;
                InsertAttachment(key, entry);
            }
        }
    }
}

// Writes the occupied node count before the tree, or reads and rebuilds the tree.
void DatabaseNodeTreeOwner::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 1) {
        int count = mTree->CountSubtree(mTree->GetRoot());
        transfer.TransferBytes(cursor, &count, sizeof(count));
        mTree->WriteNodes(cursor, mTree->GetRoot(), transfer);
    } else {
        if (!transfer.GetSkipCopy())
            ResetTree();
        int count = 0;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &count, sizeof(count));
        mTree->ReadNodes(cursor, count, transfer);
    }
}

extern const char lbl_805B4254[];

// Scans the attachment pool once for a free slot, then resets the selected slot.
extern "C" DatabaseTreeAttachment* ClaimDatabaseTreeAttachment()
{
    unsigned int start = lbl_80619328;
    while (lbl_80619324[lbl_80619328].mInUse) {
        if (++lbl_80619328 == 0x5000)
            lbl_80619328 = 0;
        if (lbl_80619328 == start)
            break;
    }
    lbl_80619324[lbl_80619328].mInUse = 1;
    lbl_80619324[lbl_80619328].mNext = 0;
    DatabaseTreeAttachment* attachment = &lbl_80619324[lbl_80619328];
    attachment->mByteKey = 0xff;
    attachment->mKey = 0;
    lbl_80619324[lbl_80619328].mKind = 0;
    lbl_80619324[lbl_80619328].mUnknownState = 0;
    return &lbl_80619324[lbl_80619328];
}

// Replaces the first attachment kind, allocating a link when needed.
void DatabaseNodeTreeOwner::WriteAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1]) {
        int byteKey = lbl_8061930C->GetTeamRow(relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment =
            node ? node->FindAttachment(attachmentKey, byteKey, ATTACHMENT_BATTING) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, ATTACHMENT_BATTING);
        }
        attachment->mPayload = input;
    }
}

// Replaces the second attachment kind, allocating a link when needed.
void DatabaseNodeTreeOwner::WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1]) {
        int byteKey = lbl_8061930C->GetTeamRow(relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment =
            node ? node->FindAttachment(attachmentKey, byteKey, ATTACHMENT_PITCHING) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, ATTACHMENT_PITCHING);
        }
        attachment->mPayload = input;
    }
}

// Adds a game's batting to a player's year with one club, or starts the year with it.
void DatabaseNodeTreeOwner::MergeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1] || input.mWords[2]) {
        DatabaseTreeAttachmentPayload before;
        if (ReadAttachmentKind1(key, attachmentKey, relatedKey, before)) {
            DatabaseTreeAttachmentPayload total;
            total.mBatting.mAtBats = before.mBatting.mAtBats + input.mBatting.mAtBats;
            total.mBatting.mGames = before.mBatting.mGames + input.mBatting.mGames;
            total.mBatting.mSteals = before.mBatting.mSteals + input.mBatting.mSteals;
            total.mBatting.mCaughtStealing =
                before.mBatting.mCaughtStealing + input.mBatting.mCaughtStealing;
            total.mBatting.mHits = before.mBatting.mHits + input.mBatting.mHits;
            total.mBatting.mRunsBattedIn =
                before.mBatting.mRunsBattedIn + input.mBatting.mRunsBattedIn;
            total.mBatting.mRuns = before.mBatting.mRuns + input.mBatting.mRuns;
            total.mBatting.mHomeRuns = before.mBatting.mHomeRuns + input.mBatting.mHomeRuns;
            total.mBatting.mTotalBases = before.mBatting.mTotalBases + input.mBatting.mTotalBases;
            total.mBatting.mStrikeouts = before.mBatting.mStrikeouts + input.mBatting.mStrikeouts;
            total.mBatting.mWalks = before.mBatting.mWalks + input.mBatting.mWalks;
            total.mBatting.mSacrificeFlies =
                before.mBatting.mSacrificeFlies + input.mBatting.mSacrificeFlies;
            WriteAttachmentKind1(key, attachmentKey, relatedKey, total);
        } else {
            WriteAttachmentKind1(key, attachmentKey, relatedKey, input);
        }
    }
}

// Adds a game's pitching to a player's year with one club, or starts the year with it. Blown saves,
// home runs and starts are left out of the sum, so those three get whatever the stack held.
void DatabaseNodeTreeOwner::MergeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1] || input.mWords[2]) {
        DatabaseTreeAttachmentPayload before;
        if (ReadAttachmentKind2(key, attachmentKey, relatedKey, before)) {
            DatabaseTreeAttachmentPayload total;
            unsigned int outs = before.mPitching.mOuts + input.mPitching.mOuts;
            total.mPitching.mEarnedRuns = before.mPitching.mEarnedRuns + input.mPitching.mEarnedRuns;
            total.mPitching.mWalks = before.mPitching.mWalks + input.mPitching.mWalks;
            total.mPitching.mInnings =
                before.mPitching.mInnings + input.mPitching.mInnings + outs / 3;
            total.mPitching.mOuts = outs % 3;
            total.mPitching.mStrikeouts = before.mPitching.mStrikeouts + input.mPitching.mStrikeouts;
            total.mPitching.mGames = before.mPitching.mGames + input.mPitching.mGames;
            total.mPitching.mWins = before.mPitching.mWins + input.mPitching.mWins;
            total.mPitching.mLosses = before.mPitching.mLosses + input.mPitching.mLosses;
            total.mPitching.mSaves = before.mPitching.mSaves + input.mPitching.mSaves;
            WriteAttachmentKind2(key, attachmentKey, relatedKey, total);
        } else {
            WriteAttachmentKind2(key, attachmentKey, relatedKey, input);
        }
    }
}

// Adds up what a player did in a year with the clubs of one level. The totals of a year are added a
// whole word at a time, so none of them may run over into the next. 1 when there was any.
template <int kind>
int DatabaseNodeTreeOwner::SumAttachments(int key, int attachmentKey, int filter,
                                          DatabaseTreeAttachmentPayload& output)
{
    unsigned int relatedKeys[128];
    memset(&output, 0, sizeof(output));
    bool found = false;
    int count = CollectFilteredRelatedKeys(key, attachmentKey, filter, relatedKeys);
    for (int i = 0; i < count; ++i) {
        DatabaseTreeAttachmentPayload year;
        memset(&year, 0, sizeof(year));
        if (relatedKeys[i]) {
            if (kind == ATTACHMENT_BATTING)
                ReadAttachmentKind1(key, attachmentKey, relatedKeys[i], year);
            else
                ReadAttachmentKind2(key, attachmentKey, relatedKeys[i], year);
            output.mWords[0] += year.mWords[0];
            output.mWords[1] += year.mWords[1];
            output.mWords[2] += year.mWords[2];
            found |= true;
        }
    }
    return found;
}

// Returns the combined first-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind1(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return SumAttachments<ATTACHMENT_BATTING>(key, attachmentKey, filter, output);
}

// Returns the combined second-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind2(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return SumAttachments<ATTACHMENT_PITCHING>(key, attachmentKey, filter, output);
}

// Collects each attachment key once, then sorts the result.
int DatabaseNodeTreeOwner::CollectSortedAttachmentKeys(int key, unsigned short* output)
{
    DatabaseTreeNode* node = mTree->FindNode(key);
    if (node == &gEmptyTreeNode)
        return 0;
    bool ownsOutput = output == 0;
    if (ownsOutput)
        output = new ((cMemHeap*)0) unsigned short[30];
    DatabaseTreeAttachment* attachment = node->mAttachments;
    int count = 0;
    if (attachment) {
        unsigned short* next = output;
        do {
            bool found = false;
            for (int i = count - 1; i >= 0; --i) {
                if (output[i] == attachment->mKey) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                *next++ = attachment->mKey;
                ++count;
            }
            attachment = attachment->mNext;
        } while (attachment);
    }
    qsort(output, count, sizeof(*output), CompareDatabaseTreeAttachmentKeys);
    if (ownsOutput && output)
        ::operator delete(output);
    return count;
}

// Collects distinct related keys from attachments with the requested key.
int DatabaseNodeTreeOwner::CollectRelatedKeys(int nodeKey, int attachmentKey, unsigned int* output)
{
    DatabaseTreeNode* node = mTree->FindNode(nodeKey);
    if (node == &gEmptyTreeNode)
        return 0;

    bool ownsOutput = output == 0;
    if (ownsOutput)
        output = new ((cMemHeap*)0) unsigned int[128];
    DatabaseTreeAttachment* attachment = node->mAttachments;
    int count = 0;
    if (attachment) {
        unsigned int* next = output;
        do {
            if (attachment->mKey == attachmentKey) {
                unsigned int key = lbl_8061930C->FindLookupKeyBySecondValue(attachment->mByteKey);
                bool found = false;
                for (int i = count - 1; i >= 0; --i) {
                    if (output[i] == key) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    *next++ = key;
                    ++count;
                }
            }
            attachment = attachment->mNext;
        } while (attachment);
    }
    if (ownsOutput && output)
        ::operator delete(output);
    return count;
}

// Clears entries whose related lookup field differs from the filter.
int DatabaseNodeTreeOwner::CollectFilteredRelatedKeys(int nodeKey, int attachmentKey, int filter,
                                                      unsigned int* output)
{
    int count = CollectRelatedKeys(nodeKey, attachmentKey, output);
    for (int i = 0; i < count; ++i) {
        if (output[i] && filter != lbl_8061930C->GetTeamLevel(output[i]))
            output[i] = 0;
    }
    return count;
}

// Rebuilds the tree from its archived records and releases the input buffer.
void DatabaseNodeTreeOwner::LoadTreeArchive()
{
    char* buffer = static_cast<char*>(LoadResource(lbl_805B4254, 0x100, 4, 0));
    char* cursor = buffer;
    DatabaseBufferReader reader;
    Transfer(cursor, reader);
    ReleaseResourceArchiveBuffer(buffer, 4);
}

// Claims and resets a free node, reusing the initial slot if the pool is full.
DatabaseTreeNode* DatabaseNodeTree::ClaimNode()
{
    unsigned int start = mNextNode;
    for (;;) {
        unsigned int index = mNextNode;
        if (!mNodes[index].mInUse)
            break;
        mNextNode = index + 1;
        if (mNextNode == 3750)
            mNextNode = 0;
        if (mNextNode == start)
            break;
    }
    mNodes[mNextNode].mInUse = 1;
    mNodes[mNextNode].mParent = 0;
    mNodes[mNextNode].mLeft = 0;
    mNodes[mNextNode].mRight = 0;
    mNodes[mNextNode].mAttachments = 0;
    return &mNodes[mNextNode];
}

// Rotates a subtree and reconnects it to its parent or the tree root.
void DatabaseNodeTree::Rotate(DatabaseTreeNode* node, DatabaseTreeLink opposite, DatabaseTreeLink direction)
{
    DatabaseTreeNode* child = (node->*direction)();
    (node->*direction)() = (child->*opposite)();
    if ((child->*opposite)() != &gEmptyTreeNode)
        (child->*opposite)()->mParent = node;

    if (child != &gEmptyTreeNode)
        child->mParent = node->mParent;
    if (node->mParent != &gEmptyTreeNode) {
        DatabaseTreeNode** parentLink;
        if (node == (node->mParent->*opposite)())
            parentLink = &(node->mParent->*opposite)();
        else
            parentLink = &(node->mParent->*direction)();
        *parentLink = child;
    } else {
        mRoot = child;
    }

    (child->*opposite)() = node;
    if (node != &gEmptyTreeNode)
        node->mParent = child;
}

// Recolors or rotates the inserted node and its ancestors for the selected side.
void DatabaseNodeTree::FixInsertionSide(DatabaseTreeNode*& node, DatabaseTreeLink inside, DatabaseTreeLink outside)
{
    DatabaseTreeNode* uncle = (node->mParent->mParent->*outside)();
    if (uncle->mColor == NODE_RED) {
        node->mParent->mColor = NODE_BLACK;
        uncle->mColor = NODE_BLACK;
        node->mParent->mParent->mColor = NODE_RED;
        node = node->mParent->mParent;
    } else {
        if (node == (node->mParent->*outside)()) {
            node = node->mParent;
            Rotate(node, inside, outside);
        }
        node->mParent->mColor = NODE_BLACK;
        node->mParent->mParent->mColor = NODE_RED;
        Rotate(node->mParent->mParent, outside, inside);
    }
}

// Repairs the red-black tree after insertion and leaves the root black.
void DatabaseNodeTree::FixInsertion(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mParent->mColor == NODE_RED) {
        if (node->mParent == node->mParent->mParent->mLeft)
            FixInsertionSide(node, &DatabaseTreeNode::LeftLink, &DatabaseTreeNode::RightLink);
        else
            FixInsertionSide(node, &DatabaseTreeNode::RightLink, &DatabaseTreeNode::LeftLink);
    }
    mRoot->mColor = NODE_BLACK;
}

// Recolors or rotates around the removed node's replacement and its sibling.
void DatabaseNodeTree::FixRemovalSide(DatabaseTreeNode*& node, DatabaseTreeLink farLink, DatabaseTreeLink nearLink)
{
    DatabaseTreeNode* sibling = (node->mParent->*farLink)();
    if (sibling->mColor == NODE_RED) {
        sibling->mColor = NODE_BLACK;
        node->mParent->mColor = NODE_RED;
        Rotate(node->mParent, nearLink, farLink);
        sibling = (node->mParent->*farLink)();
    }

    if ((sibling->*nearLink)()->mColor == NODE_BLACK && (sibling->*farLink)()->mColor == NODE_BLACK) {
        sibling->mColor = NODE_RED;
        node = node->mParent;
    } else {
        if ((sibling->*farLink)()->mColor == NODE_BLACK) {
            sibling->mLeft->mColor = NODE_BLACK;
            sibling->mColor = NODE_RED;
            Rotate(sibling, farLink, nearLink);
            sibling = (node->mParent->*farLink)();
        }
        sibling->mColor = node->mParent->mColor;
        node->mParent->mColor = NODE_BLACK;
        (sibling->*farLink)()->mColor = NODE_BLACK;
        Rotate(node->mParent, nearLink, farLink);
        node = mRoot;
    }
}

// Repairs the red-black tree after removal and blackens the final node.
void DatabaseNodeTree::FixRemoval(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mColor == NODE_BLACK) {
        if (node == node->mParent->mLeft)
            FixRemovalSide(node, &DatabaseTreeNode::RightLink, &DatabaseTreeNode::LeftLink);
        else
            FixRemovalSide(node, &DatabaseTreeNode::LeftLink, &DatabaseTreeNode::RightLink);
    }
    node->mColor = NODE_BLACK;
}

// Erases a key and copies its successor's key and attachments if both children exist.
void DatabaseNodeTree::Erase(int key)
{
    DatabaseTreeNode* entry = FindNode(key);
    if (entry == &gEmptyTreeNode)
        return;

    DatabaseTreeNode* replacement;
    if (entry->mLeft == &gEmptyTreeNode || entry->mRight == &gEmptyTreeNode) {
        replacement = entry;
    } else {
        replacement = entry->mRight;
        while (replacement->mLeft != &gEmptyTreeNode)
            replacement = replacement->mLeft;
    }

    DatabaseTreeNode* child;
    if (replacement->mLeft != &gEmptyTreeNode)
        child = replacement->mLeft;
    else
        child = replacement->mRight;

    child->mParent = replacement->mParent;
    if (replacement->mParent != &gEmptyTreeNode) {
        DatabaseTreeNode** parentLink = &replacement->mParent->mRight;
        if (replacement == replacement->mParent->mLeft)
            parentLink = &replacement->mParent->mLeft;
        *parentLink = child;
    } else {
        mRoot = child;
    }

    if (replacement != entry) {
        entry->mKey = replacement->mKey;
        entry->ClearAttachments();
        for (DatabaseTreeAttachment* attachment = replacement->mAttachments;
             attachment; attachment = attachment->mNext) {
            DatabaseTreeAttachment* copy = ClaimDatabaseTreeAttachment();
            *copy = *attachment;
            copy->mNext = 0;
            entry->AppendAttachment(copy);
        }
    }

    if (replacement->mColor == NODE_BLACK)
        FixRemoval(child);
    if (replacement == mLastFound)
        mLastFound = &gEmptyTreeNode;
    if (replacement != &gEmptyTreeNode)
        ReleaseNode(replacement);
}

// Erases the node for the supplied key and releases its attachments.
void cDatabaseTableManager::EraseTreeNode(int key)
{
    mNodeTreeOwner->EraseNode(key);
}


// Discards the current tree before restoring its contents from the archive.
void cDatabaseTableManager::ReloadTreeArchive()
{
    mNodeTreeOwner->ResetTree();
    mNodeTreeOwner->LoadTreeArchive();
}

// Rebuilds the active primary indexes while import scratch storage is available.
void cDatabaseTableManager::ImportPrimaryTableStorage()
{
    if (mPrimaryStorageActive == 1) {
        OpenNameList();
        mTable0.ClearRows();
        mTable0.ImportPrimaryRows(&mManagerTable);
        mTable0.ImportSecondaryRows(&mTable0Storage);
        mTable1.ClearRows();
        mTable1.ImportSecondaryRows(&mTable1Storage);
        mTable2.ClearRows();
        mTable2.ImportSecondaryRows(&mTable2Storage);
        mTable3.ClearRows();
        mTable3.ImportSecondaryRows(&mTable3Storage);
        mTable4.ClearRows();
        mTable4.ImportSecondaryRows(&mTable4Storage);
        CloseNameList();
    }
}

// Copies the active primary rows into their secondary storage.
void cDatabaseTableManager::PopulateSecondaryTableStorage()
{
    if (mPrimaryStorageActive == 1) {
        mManagerTable.ImportSelectedRows(&mTable0);
        mTable0Storage.PopulateFromPrimary(&mTable0);
        mTable1Storage.PopulateFromPrimary(&mTable1);
        mTable2Storage.PopulateFromPrimary(&mTable2);
        mTable3Storage.PopulateFromPrimary(&mTable3);
        mTable4Storage.PopulateFromPrimary(&mTable4);
    }
}

// Reserves archive memory for the selected transfer sections. Empty transfers need no buffer.
char* cDatabaseTableManager::AllocateTransferScratch(unsigned int* size, unsigned int sections)
{
    char* scratch = 0;
    if ((*size = GetTransferSize(sections)) != 0) {
        int heap = GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x100;
        scratch = new ((cMemHeap*)heap) char[*size];
    }
    return scratch;
}

// Reads a field by row from one of the five auxiliary indexes.
int cDatabaseTableManager::ReadAuxiliarySlotIntByRow(int field, unsigned int row, int slot) const
{
    if (slot <= 4)
        return mAuxiliaryTable.mSlots[slot]->ReadInt(field, row);
    return 0;
}

// Changes a field in one of the extended descriptor's paired subindexes.
void cDatabaseTableManager::WriteExtendedGroupSubindexIntByRow(int field, unsigned int row, int group, int subindex, int value)
{
    if (subindex <= 1 && group <= 1)
        mExtendedTable.mGroups[group].mSubindexes[subindex]->WriteInt(field, row, value);
}

// Returns the first slot that holds this row, or 5 if none does.
int cDatabaseTableManager::FindStoredSelectionSlot(int row) const
{
    for (int slot = 0; slot < 4; ++slot) {
        if (GetControllerProfile(slot) == row)
            return slot;
    }
    return 5;
}

// Searches the first word of each occupied entry in the first link list.
int cDatabaseTableManager::HasFirstLinkListWord(unsigned int word) const
{
    return HasDatabaseFirstLinkListFirstWord(mLinkRows, word);
}

// Decodes a lookup row's hex-encoded wide string into the caller's buffer.
unsigned short* cDatabaseTableManager::ReadLookupWideTextByKey(int field, unsigned int key, unsigned short* output) const
{
    char text[1024];
    ReadLookupTextByKey(field, key, text);
    USTR_decodehex(output, (const unsigned char*)text);
    return output;
}

// Refreshes the row's associated values even when the row is beyond the stored count.
void cDatabaseTableManager::SetSelectedStoredRow(int row)
{
    if (row < (int)mRows->mCount)
        mRows->mSelectedRow = row;
    UpdateUnlockedPlayers(row);
}

// Records the row designated for replacement.
void cDatabaseTableManager::SetStoredReplacementRow(int row)
{
    mRows->mReplacementRow = row;
}

// Returns the stored replacement row, including the unset value -1.
int cDatabaseTableManager::GetStoredReplacementRow() const
{
    return mRows->mReplacementRow;
}

#include "common/database/databaseload.cpp"
#include "common/database/databasequeries.cpp"
#include "common/database/leagues.cpp"
#include "common/database/staff.cpp"
#include "common/database/ingamedata/ingamestate.cpp"
#include "common/database/gamesettings.cpp"
#include "common/database/ingamedata/pitchlog.cpp"
#include "common/database/ingamedata/ingameteam.cpp"
#include "common/database/season.cpp"
#include "common/database/highscores.cpp"

// The rows of the table by their keys.
inline cHashTable* DatabaseTableDescriptor::GetLookup() const
{
    return mState;
}

// A random number below range, from the numbers of this game.
inline int cBackend::GetRandomNumber(int range, const char* file, int line)
{
    return mRandom.Random(range, file, line);
}

// The team at bat: the home team, 0, or the visitors, 1.
inline int cBackend::GetTeamAtBat() const
{
    return GetBattingSide();
}
