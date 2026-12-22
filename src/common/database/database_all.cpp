// Comparison source for the database object. Member file boundaries are unresolved.
#include "common/assetmanager/assetmanager.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databasepacking.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/locale.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "unk/calendar.h"
#include "unk/platformruntime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    strcpy(mUnknown00, sourceName);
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
        cDatabaseIndex* index = mAuxiliaryGroups[group].mIndex;
        return index->ReadFloat(field, index->FindIndexOrDefault(key));
    }
    return 0.0f;
}

// Reads a keyed float from an auxiliary slot, with zero above the last slot.
float cDatabaseTableManager::ReadAuxiliarySlotFloatByKey(int field, unsigned int key, int slot) const
{
    if (slot <= 4) {
        cDatabaseIndex* index = mAuxiliarySlots[slot];
        return index->ReadFloat(field, index->FindIndexOrDefault(key));
    }
    return 0.0f;
}

// Updates an integer in a selected auxiliary group.
void cDatabaseTableManager::WriteAuxiliaryGroupIntByKey(int field, unsigned int key, int group, int value)
{
    if (group <= 1) {
        cDatabaseIndex* index = mAuxiliaryGroups[group].mIndex;
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Updates an integer in one of the auxiliary group’s companion indexes.
void cDatabaseTableManager::WriteAuxiliaryGroupSubindexIntByKey(int field, unsigned int key, int group, int subindex, int value)
{
    if (subindex <= 1 && group <= 1) {
        cDatabaseIndex* index = mAuxiliaryGroups[group].mSubindexes[subindex];
        index->WriteInt(field, index->FindIndexOrDefault(key), value);
    }
}

// Reads an integer from one of the five auxiliary slots.
int cDatabaseTableManager::ReadAuxiliarySlotIntByKey(int field, unsigned int key, int slot) const
{
    cDatabaseIndex* index = mAuxiliarySlots[slot];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates an integer in a selected auxiliary slot.
void cDatabaseTableManager::WriteAuxiliarySlotIntByKey(int field, unsigned int key, int slot, int value)
{
    if (slot <= 4) {
        cDatabaseIndex* index = mAuxiliarySlots[slot];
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
    cDatabaseIndex* index = mLookupPairIndexes[second ? 1 : 0];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates an integer in the selected lookup index.
void cDatabaseTableManager::WriteLookupPairIntByKey(int field, unsigned int key, int second, int value)
{
    cDatabaseIndex* index = mLookupPairIndexes[second ? 1 : 0];
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads a float from one of the paired lookup indexes.
float cDatabaseTableManager::ReadLookupPairFloatByKey(int field, unsigned int key, int second) const
{
    cDatabaseIndex* index = mLookupPairIndexes[second ? 1 : 0];
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes the supplied row of the selected auxiliary group.
void cDatabaseTableManager::WriteAuxiliaryGroupIntByRow(int field, unsigned int row, int group, int value)
{
    if (group <= 1)
        mAuxiliaryGroups[group].mIndex->WriteInt(field, row, value);
}

// Writes the supplied row in an auxiliary group’s companion index.
void cDatabaseTableManager::WriteAuxiliaryGroupSubindexIntByRow(int field, unsigned int row, int group, int subindex, int value)
{
    if (subindex <= 1 && group <= 1)
        mAuxiliaryGroups[group].mSubindexes[subindex]->WriteInt(field, row, value);
}

// Writes the supplied row of one of the five auxiliary slots.
void cDatabaseTableManager::WriteAuxiliarySlotIntByRow(int field, unsigned int row, int slot, int value)
{
    if (slot <= 4)
        mAuxiliarySlots[slot]->WriteInt(field, row, value);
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

// Tests whether the descriptor's hash table contains the key.
bool DatabaseTableDescriptor::HasKey(unsigned int key) const
{
    int index;
    if (fn_800A883C(this)->Find(index, key))
        return true;
    return false;
}

// Returns the first value for the key, or -1 when the key is missing.
int DatabaseTableDescriptor::FindFirstValue(unsigned int key) const
{
    int first, second;
    fn_800A883C(this)->FindValues(first, second, key);
    return first;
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
    cDatabaseIndex* index = mAuxiliarySecondaryIndexes[secondary];
    return ReadNormalizedDatabaseField(index, field, index->FindIndexOrDefault(key));
}

// Reads the selected auxiliary index with its fallback row on a missing key.
int cDatabaseTableManager::ReadAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary) const
{
    cDatabaseIndex* index = mAuxiliarySecondaryIndexes[secondary];
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Updates the selected auxiliary index with its fallback row on a missing key.
void cDatabaseTableManager::WriteAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary, int value)
{
    cDatabaseIndex* index = mAuxiliarySecondaryIndexes[secondary];
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Returns the secondary auxiliary field's maximum.
int cDatabaseTableManager::GetAuxiliarySecondaryFieldMaximum(int field) const
{
    return mAuxiliarySecondaryIndexes[1]->GetFieldMaximum(field);
}

// Returns the secondary auxiliary field's minimum.
int cDatabaseTableManager::GetAuxiliarySecondaryFieldMinimum(int field) const
{
    return mAuxiliarySecondaryIndexes[1]->GetFieldMinimum(field);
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
    cDatabaseIndex* index = mAuxiliaryTailIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Reads a floating-point field in the last auxiliary index for the key, using the fallback row on a miss.
float cDatabaseTableManager::ReadAuxiliaryTailFloatByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mAuxiliaryTailIndex;
    return index->ReadFloat(field, index->FindIndexOrDefault(key));
}

// Writes an integer field in the last auxiliary index for the key, using the fallback row on a miss.
void cDatabaseTableManager::WriteAuxiliaryTailIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mAuxiliaryTailIndex;
    index->WriteInt(field, index->FindIndexOrDefault(key), value);
}

// Reads an integer field in the last auxiliary index at the supplied row index.
int cDatabaseTableManager::ReadAuxiliaryTailIntByRow(int field, unsigned int row) const
{
    return mAuxiliaryTailIndex->ReadInt(field, row);
}

// Writes an integer field in the last auxiliary index at the supplied row index.
void cDatabaseTableManager::WriteAuxiliaryTailIntByRow(int field, unsigned int row, int value)
{
    mAuxiliaryTailIndex->WriteInt(field, row, value);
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

extern "C" unsigned int fn_80071784(const cDatabaseIndex* index, int row);

// Returns zero until the payload table has a hash state.
unsigned int cDatabaseTableManager::CountPayloadRows() const
{
    if (!fn_800A883C(&mPayloadTable))
        return 0;
    return fn_800A883C(&mPayloadTable)->GetCount();
}

// Reads a key from the selected auxiliary index by row.
unsigned int cDatabaseTableManager::GetAuxiliaryGroupRowKey(int row, int group) const
{
    return fn_80071784(mAuxiliaryGroups[group].mIndex, row);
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
    return fn_80071784(mPayloadTable.mIndex, row);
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
    cDatabaseIndex* index = mSecondaryPayloadIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes an integer field of the secondary payload index using the fallback row on a miss.
void cDatabaseTableManager::WriteSecondaryPayloadIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mSecondaryPayloadIndex;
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
    return ReadDatabasePayloadRowWord(mPayloadStore, forwarded, row, field);
}

// Writes the word selected by row and field.
void cDatabaseTableManager::WritePayloadRowWord(int forwarded, unsigned int row, unsigned char field,
                                                unsigned int value)
{
    WriteDatabasePayloadRowWord(mPayloadStore, forwarded, row, field, value);
}

// Returns the high flag from the packed payload status word.
unsigned int cDatabaseTableManager::GetPayloadHighFlag(int forwarded) const
{
    return GetDatabasePayloadHighFlag(mPayloadStore, forwarded);
}

// Sets the high flag from the supplied nonzero test.
void cDatabaseTableManager::SetPayloadHighFlag(int forwarded, int enabled)
{
    SetDatabasePayloadHighFlag(mPayloadStore, forwarded, enabled);
}

// Reads the active entry count from the packed payload status word.
unsigned int cDatabaseTableManager::CountPayloadEntries(int forwarded) const
{
    return CountDatabasePayloadEntries(mPayloadStore, forwarded);
}

// Reads the first stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntryFirstWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFirstWord(mPayloadStore, forwarded, entry);
}

// Reads the second stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntrySecondWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntrySecondWord(mPayloadStore, forwarded, entry);
}

// Reads the third stored word as a signed value.
int cDatabaseTableManager::GetPayloadEntryThirdWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryThirdWord(mPayloadStore, forwarded, entry);
}

// Reads the fourth stored word as a signed value.
int cDatabaseTableManager::GetPayloadEntryFourthWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFourthWord(mPayloadStore, forwarded, entry);
}

// Reads the fifth stored word at the supplied entry index.
unsigned int cDatabaseTableManager::GetPayloadEntryFifthWord(int forwarded, unsigned int entry) const
{
    return GetDatabasePayloadEntryFifthWord(mPayloadStore, forwarded, entry);
}

// Resets the entry count and reinitializes the entry fields.
void cDatabaseTableManager::ResetPayloadEntries(int forwarded)
{
    ResetDatabasePayloadEntries(mPayloadStore, forwarded);
}

// Appends an entry while the payload has spare capacity.
void cDatabaseTableManager::AppendPayloadEntry(int forwarded, unsigned int first, unsigned int second,
                                               int third, unsigned int fifth, int fourth)
{
    AppendDatabasePayloadEntry(mPayloadStore, forwarded, first, second, third, fifth, fourth);
}

// Reads an integer field of the lookup tail index using the fallback row on a miss.
int cDatabaseTableManager::ReadLookupTailIntByKey(int field, unsigned int key) const
{
    cDatabaseIndex* index = mLookupTailIndex;
    return index->ReadInt(field, index->FindIndexOrDefault(key));
}

// Writes an integer field of the lookup tail index using the fallback row on a miss.
void cDatabaseTableManager::WriteLookupTailIntByKey(int field, unsigned int key, int value)
{
    cDatabaseIndex* index = mLookupTailIndex;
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
    return ReadNormalizedDatabaseField(mAuxiliarySecondaryIndexes[secondary], field, row);
}

// Reads an integer field in the selected auxiliary secondary table.
int cDatabaseTableManager::ReadAuxiliarySecondaryIntByRow(int field, unsigned int row, int secondary) const
{
    return mAuxiliarySecondaryIndexes[secondary]->ReadInt(field, row);
}

// Tests whether a pair list contains the given first word.
int cDatabaseTableManager::HasIndexedRowPairFirstWord(unsigned int key, unsigned int pairList, unsigned int word) const
{
    unsigned int index = 0;
    unsigned int count = CountIndexedRowPairs(key, pairList);
    for (; index < count; ++index) {
        if (GetIndexedRowPairFirstWord(key, pairList, index) == word)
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
        value = 100;
        break;
    case 19:
        value = 100;
        break;
    case 20:
        value = 100;
        break;
    case 21:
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
    }
    return value;
}

// Reads an unsigned packed field, returning zero for a missing row or selector.
int DatabaseWideRowIndex::ReadInt(int field, unsigned int row)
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
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 32767 ? 32767 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 1023 ? 1023 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 3 ? 3 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 15 ? 15 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 15:
        mRows[row].mField15 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 16:
        mRows[row].mField16 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 17:
        mRows[row].mField17 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 18:
        mRows[row].mField18 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 19:
        mRows[row].mField19 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 20:
        mRows[row].mField20 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 21:
        mRows[row].mField21 = value > 100 ? 100 : value < 0 ? 0 : value;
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
    float value = ReadInt(3, row) + 48;
    return value;
}

// Restores the stored field's numeric offset before converting it to float.
float DatabaseWideRowIndex::ReadField4WithOffset(unsigned int row)
{
    float value = ReadInt(4, row) + 100;
    return value;
}

// Converts the first stored column to the calendar month for the float reader.
float DatabaseWideRowIndex::ReadDateMonth(unsigned int row)
{
    return fn_80329FA0(ReadInt(0, row)).month;
}

// Converts the first stored column to the calendar year for the float reader.
float DatabaseWideRowIndex::ReadDateYear(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.year;
}

// Converts the first stored column to the calendar day for the float reader.
float DatabaseWideRowIndex::ReadDateDay(unsigned int row)
{
    PackedCalendarDate date = fn_80329FA0(ReadInt(0, row));
    return date.day;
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
    mLevel = fn_80078A38(lbl_8061930C, key);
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

extern "C" DatabaseWideRowIndex::Row* fn_80085C10(DatabaseWideRowIndex::Row* destination,
    const DatabaseCompactIndexRow* source);

// Imports each secondary row into the primary record for its key.
void DatabaseTable0PrimaryDescriptor::ImportSecondaryRows(const DatabaseTable0SecondaryDescriptor* source)
{
    if (!mIndex)
        return;

    const DatabaseCompactRowIndex* sourceIndex = source->mIndex;
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        unsigned int key = fn_80071784(sourceIndex, row);
        InsertKey(key);
        int destination = FindFirstValue(key);
        const DatabaseCompactIndexRow* data = sourceIndex->GetRow(row);
        fn_80085C10(&((DatabaseWideRowIndex*)mIndex)->mRows[destination], data);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        unsigned int key = fn_80071784(sourceIndex, row);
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
        *source = fn_802B9300(lbl_80619764[localeIndex], 0, 14, 0);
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
    IndexGroup group = mGroups[0];
    char sourceName[16];
    mGroups[0] = mGroups[1];
    mGroups[1] = group;
    strcpy(sourceName, mGroups[0].mIndex->GetSourceName());
    strcpy(mGroups[1].mIndex->GetSourceName(), sourceName);
    const char* emptySource = lbl_805B2CB0;
    strcpy(mGroups[0].mIndex->GetSourceName(), emptySource);
    strcpy(sourceName, mGroups[0].mSubindexes[1]->GetSourceName());
    strcpy(mGroups[1].mSubindexes[1]->GetSourceName(), sourceName);
    strcpy(mGroups[0].mSubindexes[1]->GetSourceName(), emptySource);
    strcpy(sourceName, mGroups[0].mSubindexes[0]->GetSourceName());
    strcpy(mGroups[1].mSubindexes[0]->GetSourceName(), sourceName);
    strcpy(mGroups[0].mSubindexes[0]->GetSourceName(), emptySource);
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

// Clears the selected paired-row store and its active count.
void cDatabaseTableManager::ClearPairedRows(int array)
{
    mPairedRows[array]->Clear();
}

// Appends a record to the selected store and returns its insertion index.
unsigned int cDatabaseTableManager::AppendPairedRow(int array, unsigned int firstTag, unsigned int secondTag,
                                                    int sortKey, int value, int flag)
{
    return mPairedRows[array]->Append(firstTag, secondTag, sortKey, value, flag);
}

// Marks an existing row in the selected paired-row store.
void cDatabaseTableManager::MarkPairedRow(int array, unsigned int row)
{
    mPairedRows[array]->MarkRow(row);
}

// Reports whether the selected store falls back at its code boundary.
int cDatabaseTableManager::UsesPairedRowFallback(int array) const
{
    return mPairedRows[array]->GetCodeBoundary().mUsedFallback;
}

// Reads the key chosen across all paired-row stores.
int cDatabaseTableManager::GetPairedRowBoundaryKey() const
{
    int sortKey = 0;
    GetPairedRowBoundary(&sortKey, 0);
    return sortKey;
}

// Reads the value chosen across all paired-row stores.
int cDatabaseTableManager::GetPairedRowBoundaryValue() const
{
    int value = 0;
    GetPairedRowBoundary(0, &value);
    return value;
}

// Finds the end of the selected store's initial run of coded rows.
unsigned int cDatabaseTableManager::FindPairedRowCodeBoundary(int array) const
{
    return mPairedRows[array]->FindCodeBoundary();
}

// Counts the active rows in the selected paired-row store.
unsigned int cDatabaseTableManager::CountPairedRows(int array) const
{
    return mPairedRows[array]->GetCount();
}

// Supplies the active row's final index, or -1 for an empty store.
int cDatabaseTableManager::GetLastPairedRowIndex(int array) const
{
    return mPairedRows[array]->GetLastIndex();
}

// Reads a packed element's lookup tag.
unsigned int cDatabaseTableManager::GetPairedRowTag(unsigned int row, int element, int array) const
{
    return mPairedRows[array]->GetRow(row).mValues[element].mTag;
}

// Reads a row's unsigned sort key.
unsigned short cDatabaseTableManager::GetPairedRowSortKey(unsigned int row, int array) const
{
    return mPairedRows[array]->GetRow(row).mHeaderFields.mSortKey;
}

// Decodes the row's biased ten-bit header value.
unsigned int cDatabaseTableManager::GetPairedRowHeaderValue(unsigned int row, int array) const
{
    unsigned int header = mPairedRows[array]->GetRow(row).mPackedHeader;
    return ((header >> 6) & 0x3FF) + 0x21C;
}

// Reads the single-bit header flag separately from the row code.
unsigned int cDatabaseTableManager::GetPairedRowHeaderFlag(unsigned int row, int array) const
{
    return (mPairedRows[array]->GetRow(row).mPackedHeader >> 5) & 1;
}

// Reads the row's five-bit header code.
unsigned int cDatabaseTableManager::GetPairedRowHeaderCode(unsigned int row, int array) const
{
    return mPairedRows[array]->GetRow(row).mPackedHeader & 0x1F;
}

// Checks whether the row's five-bit header code is present.
int cDatabaseTableManager::HasPairedRowHeaderCode(unsigned int row, int array) const
{
    return (mPairedRows[array]->GetRow(row).mPackedHeader & 0x1F) != 0;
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
unsigned int cDatabaseTableManager::GetLinkRowSectionValue(unsigned int row, unsigned int section, unsigned int index) const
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

extern "C" {
int fn_8007DC08(const cDatabaseTableManager* manager, unsigned int key, unsigned int word, unsigned int section, int* position);
void fn_8053B450(DatabaseIndexedRow* row, unsigned int word);
}

// The callers supply a key that resolves to an existing row.
inline DatabaseIndexedRow* DatabaseIndexedRowStore::GetRow(unsigned int key) const
{
    int index = this->FindRowIndex(key);
    return mRows + index;
}

// Returns the number of byte positions in one indexed section.
int cDatabaseTableManager::GetIndexedRowSectionByteCapacity(unsigned int key, unsigned int) const
{
    mIndexedRows->FindRowIndex(key);
    return 10;
}

// Returns the number of mapped positions in one indexed section.
int cDatabaseTableManager::GetIndexedRowSectionMappingCapacity(unsigned int key, unsigned int) const
{
    mIndexedRows->FindRowIndex(key);
    return 9;
}

// Tests whether a section contains the requested word.
int cDatabaseTableManager::HasIndexedRowSectionWord(unsigned int key, unsigned int word, unsigned int section) const
{
    int position;
    return fn_8007DC08(this, key, word, section, &position);
}

// Finds a word and its position in a section’s mapped slots.
int cDatabaseTableManager::FindIndexedRowSectionMappedWord(unsigned int key, unsigned int word, unsigned int section, int* position) const
{
    int count = GetIndexedRowSectionMappingCapacity(key, section);
    *position = 0;
    while (*position < count) {
        if (fn_8007DF5C(this, key, section, *position) == word)
            return 1;
        ++*position;
    }
    return 0;
}

// Tests whether a section’s mapped positions contain the requested word.
int cDatabaseTableManager::HasIndexedRowSectionMappedWord(unsigned int key, unsigned int word, unsigned int section) const
{
    int position;
    return FindIndexedRowSectionMappedWord(key, word, section, &position);
}

// Returns every indexed row to the start of its sequence.
void cDatabaseTableManager::ResetIndexedRowSequenceCursors()
{
    DatabaseIndexedRowStore* rows = mIndexedRows;
    for (unsigned int index = 0; index < rows->mCount; ++index)
        DatabaseIndexedRowResetSequenceCursor(&rows->mRows[index]);
}

// Counts the occupied entries in the five-slot sequence.
unsigned int cDatabaseTableManager::CountIndexedRowSequence(unsigned int key) const
{
    return DatabaseIndexedRowCountSequenceWords(mIndexedRows->GetRow(key));
}

// Reads the word selected by a sequence position, or zero for an unused slot.
unsigned int cDatabaseTableManager::GetIndexedRowSequenceWord(unsigned int key, unsigned int position) const
{
    return ReadDatabaseIndexedRowSequenceWord(mIndexedRows->GetRow(key), position);
}

// Reads a sequence entry's stored byte index.
unsigned char cDatabaseTableManager::GetIndexedRowSequenceIndex(unsigned int key, unsigned int position) const
{
    return static_cast<unsigned char>(DatabaseIndexedRowGetSequenceIndex(mIndexedRows->GetRow(key), position));
}

// Reads the word at the current sequence position, or zero when it is absent.
unsigned int cDatabaseTableManager::GetIndexedRowCurrentWord(unsigned int key) const
{
    return ReadDatabaseIndexedRowCurrentWord(mIndexedRows->GetRow(key));
}

// Reads the backing index at the current cursor, including the unused-slot marker.
unsigned char cDatabaseTableManager::GetIndexedRowCurrentSequenceIndex(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mSequence.mIndexes[rows->mRows[index].mSequence.mPosition];
}

// Appends a word's index to the first unused sequence slot.
void cDatabaseTableManager::AppendIndexedRowSequenceWord(unsigned int key, unsigned int word)
{
    AppendDatabaseIndexedRowSequenceWord(mIndexedRows->GetRow(key), word);
}

// Stores a word's index at the given position, using the empty marker for a zero word.
void cDatabaseTableManager::SetIndexedRowSequenceWord(unsigned int key, unsigned int word, unsigned int position)
{
    SetDatabaseIndexedRowSequenceWord(mIndexedRows->GetRow(key), word, position);
}

// Advances the sequence cursor and wraps at the stored count.
void cDatabaseTableManager::AdvanceIndexedRowSequence(unsigned int key)
{
    AdvanceDatabaseIndexedRowSequence(mIndexedRows->GetRow(key));
}

// Moves the sequence cursor to the first occurrence of the requested word.
void cDatabaseTableManager::SelectIndexedRowSequenceWord(unsigned int key, unsigned int word)
{
    SelectDatabaseIndexedRowSequenceWord(mIndexedRows->GetRow(key), word);
}

// Finds a word and its position in the fixed five-slot sequence.
int cDatabaseTableManager::FindIndexedRowSequenceWord(unsigned int key, unsigned int word, int* position) const
{
    for (*position = 0; *position < 5; ++*position) {
        if (GetIndexedRowSequenceWord(key, *position) == word)
            return 1;
    }
    return 0;
}

// Tests whether the sequence contains the requested word.
bool cDatabaseTableManager::HasIndexedRowSequenceWord(unsigned int key, unsigned int word) const
{
    return FindDatabaseIndexedRowSequenceWord(mIndexedRows->GetRow(key), word) != -1;
}

// Adds the backing-word index to the first list if there is room.
void cDatabaseTableManager::AppendIndexedRowFirstListWord(unsigned int key, unsigned int word)
{
    DatabaseIndexedRow& row = *mIndexedRows->GetRow(key);
    unsigned char wordIndex = static_cast<unsigned char>(IndexedRowFindBackingWord(&row, word));
    DatabaseIndexedWordList& list = row.mLists[0];
    if (list.mCount < list.mCapacity) {
        list.mIndexes[list.mCount] = wordIndex;
        ++list.mCount;
    }
}

// Finds a word and its position in the first indexed list.
int cDatabaseTableManager::FindIndexedRowFirstListWord(unsigned int key, unsigned int word, int* position) const
{
    for (*position = 0; *position < CountIndexedRowFirstListWords(key); ++*position) {
        if (fn_8007E74C(this, key, *position) == word)
            return 1;
    }
    return 0;
}

// Tests whether the first list contains the requested word.
int cDatabaseTableManager::HasIndexedRowFirstListWord(unsigned int key, unsigned int word) const
{
    int position;
    return FindIndexedRowFirstListWord(key, word, &position);
}

// Finds a word and its position in the second indexed list.
int cDatabaseTableManager::FindIndexedRowSecondListWord(unsigned int key, unsigned int word, int* position) const
{
    for (*position = 0; *position < CountIndexedRowSecondListWords(key); ++*position) {
        if (fn_8007EA4C(this, key, *position) == word)
            return 1;
    }
    return 0;
}

// Tests whether the second list contains the requested word.
int cDatabaseTableManager::HasIndexedRowSecondListWord(unsigned int key, unsigned int word) const
{
    int position;
    return FindIndexedRowSecondListWord(key, word, &position);
}

// Finds a word and its position in the third indexed list.
int cDatabaseTableManager::FindIndexedRowThirdListWord(unsigned int key, unsigned int word, int* position) const
{
    for (*position = 0; *position < CountIndexedRowThirdListWords(key); ++*position) {
        if (fn_8007ED4C(this, key, *position) == word)
            return 1;
    }
    return 0;
}

// Tests whether the third list contains the requested word.
int cDatabaseTableManager::HasIndexedRowThirdListWord(unsigned int key, unsigned int word) const
{
    int position;
    return FindIndexedRowThirdListWord(key, word, &position);
}

// Finds a word and its position in the fourth indexed list.
int cDatabaseTableManager::FindIndexedRowFourthListWord(unsigned int key, unsigned int word, int* position) const
{
    for (*position = 0; *position < CountIndexedRowFourthListWords(key); ++*position) {
        if (fn_8007F04C(this, key, *position) == word)
            return 1;
    }
    return 0;
}

// Tests whether the fourth list contains the requested word.
int cDatabaseTableManager::HasIndexedRowFourthListWord(unsigned int key, unsigned int word) const
{
    int position;
    return FindIndexedRowFourthListWord(key, word, &position);
}

// Removes the first matching word while keeping the remaining entries in order.
void cDatabaseTableManager::RemoveIndexedRowThirdListWord(unsigned int key, unsigned int word)
{
    DatabaseIndexedRow* row = mIndexedRows->GetRow(key);
    for (int position = 0; position < CountDatabaseIndexedRowThirdListWords(row); ++position) {
        if (ReadDatabaseIndexedRowThirdListWord(row, static_cast<unsigned char>(position)) == word) {
            DatabaseIndexedWordList& list = row->mLists[2];
            if (static_cast<unsigned int>(position) < list.mCount) {
                for (unsigned int next = position; next < list.mCount; ++next)
                    list.mIndexes[next] = list.mIndexes[next + 1];
                --list.mCount;
            }
            return;
        }
    }
}

// Tests whether the row's backing array contains the requested word.
bool cDatabaseTableManager::HasIndexedRowWord(unsigned int word, unsigned int key) const
{
    return static_cast<unsigned char>(FindDatabaseIndexedRowByteIndex(mIndexedRows->GetRow(key), word)) != 0xFF;
}

// Removes a word from the backing array and its associated lists.
void cDatabaseTableManager::RemoveIndexedRowWord(unsigned int key, unsigned int word)
{
    fn_8053B450(mIndexedRows->GetRow(key), word);
}

// Resets the indexed row and optionally preserves its two pair groups.
void cDatabaseTableManager::ResetIndexedRow(unsigned int key, int keepPairs)
{
    DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    ResetDatabaseIndexedRowAt(rows, index, keepPairs);
}

// Appends a word to the first empty tail slot and reports whether it fit.
int cDatabaseTableManager::AppendIndexedRowTailWord(unsigned int key, unsigned int word)
{
    return IndexedRowAppendTailWord(mIndexedRows->GetRow(key), word);
}

// Removes a matching tail word and closes the gap.
void cDatabaseTableManager::RemoveIndexedRowTailWord(unsigned int key, unsigned int word)
{
    IndexedRowRemoveTailWord(mIndexedRows->GetRow(key), word);
}

// Counts the occupied words at the front of the tail list.
unsigned int cDatabaseTableManager::CountIndexedRowTailWords(unsigned int key) const
{
    return IndexedRowCountTailWords(mIndexedRows->GetRow(key));
}

// Clears the three tail words.
void cDatabaseTableManager::ClearIndexedRowTailWords(unsigned int key)
{
    IndexedRowClearTailWords(mIndexedRows->GetRow(key));
}

// Tests whether the fixed tail contains the requested word.
int cDatabaseTableManager::HasIndexedRowTailWord(unsigned int key, unsigned int word) const
{
    return IndexedRowHasTailWord(mIndexedRows->GetRow(key), word);
}

// Appends two words to one group of pairs and reports whether they fit.
int cDatabaseTableManager::AppendIndexedRowPair(unsigned int key, unsigned int group, unsigned int firstWord, unsigned int secondWord)
{
    return IndexedRowAppendPair(mIndexedRows->GetRow(key), group, firstWord, secondWord);
}

// Removes a pair by its first word and compacts the selected group.
void cDatabaseTableManager::RemoveIndexedRowPair(unsigned int key, unsigned int group, unsigned int firstWord)
{
    IndexedRowRemovePair(mIndexedRows->GetRow(key), group, firstWord);
}

// Counts leading occupied pairs, up to two per group.
unsigned int cDatabaseTableManager::CountIndexedRowPairs(unsigned int key, unsigned int group) const
{
    return IndexedRowCountPairs(mIndexedRows->GetRow(key), group);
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
        case 0:
            strcpy(output, mRows[row].mText + Row::FirstText);
            break;
        case 1:
            strcpy(output, mRows[row].mText + Row::SecondText);
            break;
        case 2:
            strcpy(output, mRows[row].mText + Row::ThirdText);
            break;
        case 3:
            strcpy(output, mRows[row].mText + Row::FourthText);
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
    cDatabaseIndex* secondary = mPairIndexes[1];
    cDatabaseIndex* primary = mPairIndexes[0];
    mPairIndexes[0] = secondary;
    mPairIndexes[1] = primary;
    strcpy(savedName, secondary->GetSourceName());
    strcpy(mPairIndexes[1]->GetSourceName(), savedName);
    strcpy(mPairIndexes[0]->GetSourceName(), lbl_805B2CB0);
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
    cDatabaseTableManager::IndexGroup group = mGroups[0];
    char sourceName[16];
    mGroups[0] = mGroups[1];
    mGroups[1] = group;
    cDatabaseIndex* slot = mSlots[0];
    mSlots[0] = mSlots[1];
    mSlots[1] = slot;
    strcpy(sourceName, mGroups[0].mIndex->GetSourceName());
    strcpy(mGroups[1].mIndex->GetSourceName(), sourceName);
    const char* emptySource = lbl_805B2CB0;
    strcpy(mGroups[0].mIndex->GetSourceName(), emptySource);
    strcpy(sourceName, mGroups[0].mSubindexes[1]->GetSourceName());
    strcpy(mGroups[1].mSubindexes[1]->GetSourceName(), sourceName);
    strcpy(mGroups[0].mSubindexes[1]->GetSourceName(), emptySource);
    strcpy(sourceName, mGroups[0].mSubindexes[0]->GetSourceName());
    strcpy(mGroups[1].mSubindexes[0]->GetSourceName(), sourceName);
    strcpy(mGroups[0].mSubindexes[0]->GetSourceName(), emptySource);
    strcpy(sourceName, mSlots[0]->GetSourceName());
    strcpy(mSlots[1]->GetSourceName(), sourceName);
    strcpy(mSlots[0]->GetSourceName(), emptySource);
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
    unsigned int secondary = 0;
    if (mState != 0) {
        delete mState;
        mState = 0;
    }
    if (mIndex != 0) {
        delete mIndex;
        mIndex = 0;
    }
    for (; secondary < 2; ++secondary) {
        if (mSecondaryIndexes[secondary]) {
            delete mSecondaryIndexes[secondary];
            mSecondaryIndexes[secondary] = 0;
        }
    }
    for (unsigned int group = 0; group < 2; ++group) {
        if (mGroups[group].mIndex) {
            delete mGroups[group].mIndex;
            mGroups[group].mIndex = 0;
        }
        for (int companion = 0; companion < 2; ++companion) {
            if (mGroups[group].mSubindexes[companion]) {
                delete mGroups[group].mSubindexes[companion];
                mGroups[group].mSubindexes[companion] = 0;
            }
        }
    }
    for (unsigned int slot = 0; slot < 5; ++slot) {
        if (mSlots[slot]) {
            delete mSlots[slot];
            mSlots[slot] = 0;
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

// Reads the stored word index at a section position.
unsigned char cDatabaseTableManager::GetIndexedRowSectionIndex(unsigned int key, unsigned int section, unsigned int position) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mSections[section].mIndexes[position];
}

// Selects a backing word for a section position. A zero word clears the position.
void cDatabaseTableManager::SetIndexedRowSectionWord(unsigned int key, unsigned int section, unsigned int position, unsigned int word)
{
    DatabaseIndexedRow* row = mIndexedRows->GetRow(key);
    if (word != 0) {
        unsigned char index = static_cast<unsigned char>(IndexedRowFindBackingWord(row, word));
        SetDatabaseIndexedRowSectionIndex(row, section, position, index);
    } else {
        SetDatabaseIndexedRowSectionIndex(row, section, position, 0xFF);
    }
}

// Reads the position of the sequence cursor.
unsigned int cDatabaseTableManager::GetIndexedRowSequencePosition(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mSequence.mPosition;
}

// Returns the low byte of the backing word count.
unsigned char cDatabaseTableManager::GetIndexedRowWordCount(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return static_cast<unsigned char>(rows->mRows[index].mWordCount);
}

// Returns the number of occupied entries in the first word list.
int cDatabaseTableManager::CountIndexedRowFirstListWords(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mLists[0].mCount;
}

// Returns the number of occupied entries in the second word list.
int cDatabaseTableManager::CountIndexedRowSecondListWords(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mLists[1].mCount;
}

// Returns the number of occupied entries in the third word list.
int cDatabaseTableManager::CountIndexedRowThirdListWords(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mLists[2].mCount;
}

// Returns the number of occupied entries in the fourth word list.
int cDatabaseTableManager::CountIndexedRowFourthListWords(unsigned int key) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mLists[3].mCount;
}

// Writes the mapping used at the requested section position.
void cDatabaseTableManager::SetIndexedRowSectionMapping(unsigned int key, unsigned int section, unsigned int position, unsigned int mapping)
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    rows->mRows[index].mSections[section].mMappings[position] = mapping;
}

// Reads the mapping used at the requested section position.
unsigned int cDatabaseTableManager::GetIndexedRowSectionMapping(unsigned int key, unsigned int section, unsigned int position) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mSections[section].mMappings[position];
}

// Reads a word from the row's three-entry tail array.
unsigned int cDatabaseTableManager::GetIndexedRowTailWord(unsigned int key, unsigned int position) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mTailWords[position];
}

// Reads the first word of a pair in a tail group.
unsigned int cDatabaseTableManager::GetIndexedRowPairFirstWord(unsigned int key, unsigned int group, unsigned int position) const
{
    const DatabaseIndexedRowStore* rows = mIndexedRows;
    int index = rows->FindRowIndex(key);
    return rows->mRows[index].mPairs[group][position].mFirst;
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
extern "C" DatabaseCompactIndexRow* PackDatabaseTable0Row(DatabaseCompactIndexRow* destination, const DatabaseWideRowIndex::Row* source)
{
    const unsigned short baseYear = fn_80329FA0(1).year;
    const unsigned short rowYear = fn_80329FA0(source->mField0).year;
    destination->mFields.mYearOffset = rowYear - baseYear;
    destination->mFields.mFirstCode = source->mField15;
    destination->mFields.mSecondCode = source->mField16;
    return destination;
}

// Packs each eligible primary row into the secondary row selected by its key.
void DatabaseTable0SecondaryDescriptor::PopulateFromPrimary(const DatabaseTable0PrimaryDescriptor* source)
{
    if (!mIndex)
        return;

    DatabaseWideRowIndex* sourceIndex = static_cast<DatabaseWideRowIndex*>(source->mIndex);
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        if (sourceIndex->ReadInt(17, row) != 0)
            continue;
        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        if (sourceIndex->ReadInt(9, row) != 0)
            continue;
        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        if (sourceIndex->ReadInt(9, row) != 0)
            continue;
        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        if (sourceIndex->ReadInt(3, row) != 0)
            continue;
        unsigned int key = fn_80071784(sourceIndex, row);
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
    for (int row = 0;; ++row) {
        int count;
        if (fn_800A883C(source))
            count = fn_800A883C(source)->GetCount();
        else
            count = 0;
        if (row >= count)
            break;

        if (sourceIndex->ReadInt(6, row) != 0)
            continue;
        unsigned int key = fn_80071784(sourceIndex, row);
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

// The native tree uses fixed 24-byte nodes with a separate attachment chain.
struct DatabaseTreeNode
{
    ~DatabaseTreeNode();
    DatabaseTreeAttachment* FindAttachment(int key, int byteKey, int kind) const;
    void ClearAttachments();
    void AppendAttachment(DatabaseTreeAttachment* attachment);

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
extern DatabaseTreeNode lbl_8061932C;
extern "C" void fn_80082944(DatabaseNodeTree* tree, int key, DatabaseTreeAttachment* attachment);
extern "C" int fn_80083778(DatabaseNodeTree* tree, int key, int attachmentKey, int relatedKey,
                           DatabaseTreeAttachment* entry, int kind);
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
    while (node != &lbl_8061932C) {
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
    if (node->mLeft != &lbl_8061932C)
        count = CountSubtree(node->mLeft);
    if (node != &lbl_8061932C)
        ++count;
    if (node->mRight != &lbl_8061932C)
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
    while (mRoot != &lbl_8061932C)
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
    fn_80082944(this, key, attachment);
}

// Copies the payload of the attachment tagged kind one.
int DatabaseNodeTreeOwner::ReadAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = fn_80083778(mTree, key, attachmentKey, relatedKey, &attachment, 1);
    output = attachment.mPayload;
    return found;
}

// Copies the payload of the attachment tagged kind two.
int DatabaseNodeTreeOwner::ReadAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = fn_80083778(mTree, key, attachmentKey, relatedKey, &attachment, 2);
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
    mLastFound = mRoot = &lbl_8061932C;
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
    mLastFound = mRoot = &lbl_8061932C;
}

// Writes keys in tree order, each followed by its attachment count and records.
void DatabaseNodeTree::WriteNodes(char*& cursor, DatabaseTreeNode* node, DatabaseBufferTransfer& transfer)
{
    if (node->mLeft != &lbl_8061932C)
        WriteNodes(cursor, node->mLeft, transfer);

    if (node != &lbl_8061932C) {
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

    if (node->mRight != &lbl_8061932C)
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
                fn_80082944(this, key, entry);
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

extern "C" int fn_8007A0D0(const cDatabaseTableManager* manager, unsigned int key);
extern "C" int fn_8035300C(DatabaseNodeTreeOwner* owner, int key, int attachmentKey, int filter,
                           DatabaseTreeAttachmentPayload& output);
extern "C" int fn_80353110(DatabaseNodeTreeOwner* owner, int key, int attachmentKey, int filter,
                           DatabaseTreeAttachmentPayload& output);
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
        int byteKey = fn_8007A0D0(lbl_8061930C, relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment = node ? node->FindAttachment(attachmentKey, byteKey, 1) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, 1);
        }
        attachment->mPayload = input;
    }
}

// Replaces the second attachment kind, allocating a link when needed.
void DatabaseNodeTreeOwner::WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1]) {
        int byteKey = fn_8007A0D0(lbl_8061930C, relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment = node ? node->FindAttachment(attachmentKey, byteKey, 2) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, 2);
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

// Returns the combined first-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind1(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return fn_8035300C(this, key, attachmentKey, filter, output);
}

// Returns the combined second-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind2(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return fn_80353110(this, key, attachmentKey, filter, output);
}

// Collects each attachment key once, then sorts the result.
int DatabaseNodeTreeOwner::CollectSortedAttachmentKeys(int key, unsigned short* output)
{
    DatabaseTreeNode* node = mTree->FindNode(key);
    if (node == &lbl_8061932C)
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
    if (node == &lbl_8061932C)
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
        if (output[i] && filter != fn_80078A38(lbl_8061930C, output[i]))
            output[i] = 0;
    }
    return count;
}

// Rebuilds the tree from its archived records and releases the input buffer.
void DatabaseNodeTreeOwner::LoadTreeArchive()
{
    char* buffer = static_cast<char*>(fn_802B9300(lbl_805B4254, 0x100, 4, 0));
    char* cursor = buffer;
    DatabaseBufferReader reader;
    Transfer(cursor, reader);
    ReleaseResourceArchiveBuffer(buffer, 4);
}

extern const DatabaseTreeLink lbl_805B4244;
extern const DatabaseTreeLink lbl_805B424C;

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
    if ((child->*opposite)() != &lbl_8061932C)
        (child->*opposite)()->mParent = node;

    if (child != &lbl_8061932C)
        child->mParent = node->mParent;
    if (node->mParent != &lbl_8061932C) {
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
    if (node != &lbl_8061932C)
        node->mParent = child;
}

// Recolors or rotates the inserted node and its ancestors for the selected side.
void DatabaseNodeTree::FixInsertionSide(DatabaseTreeNode*& node, DatabaseTreeLink inside, DatabaseTreeLink outside)
{
    DatabaseTreeNode* uncle = (node->mParent->mParent->*outside)();
    if (uncle->mColor == 1) {
        node->mParent->mColor = 0;
        uncle->mColor = 0;
        node->mParent->mParent->mColor = 1;
        node = node->mParent->mParent;
    } else {
        if (node == (node->mParent->*outside)()) {
            node = node->mParent;
            Rotate(node, inside, outside);
        }
        node->mParent->mColor = 0;
        node->mParent->mParent->mColor = 1;
        Rotate(node->mParent->mParent, outside, inside);
    }
}

// Repairs the red-black tree after insertion and leaves the root black.
void DatabaseNodeTree::FixInsertion(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mParent->mColor == 1) {
        if (node->mParent == node->mParent->mParent->mLeft)
            FixInsertionSide(node, lbl_805B4244, lbl_805B424C);
        else
            FixInsertionSide(node, lbl_805B424C, lbl_805B4244);
    }
    mRoot->mColor = 0;
}

// Recolors or rotates around the removed node's replacement and its sibling.
void DatabaseNodeTree::FixRemovalSide(DatabaseTreeNode*& node, DatabaseTreeLink farLink, DatabaseTreeLink nearLink)
{
    DatabaseTreeNode* sibling = (node->mParent->*farLink)();
    if (sibling->mColor == 1) {
        sibling->mColor = 0;
        node->mParent->mColor = 1;
        Rotate(node->mParent, nearLink, farLink);
        sibling = (node->mParent->*farLink)();
    }

    if ((sibling->*nearLink)()->mColor == 0 && (sibling->*farLink)()->mColor == 0) {
        sibling->mColor = 1;
        node = node->mParent;
    } else {
        if ((sibling->*farLink)()->mColor == 0) {
            sibling->mLeft->mColor = 0;
            sibling->mColor = 1;
            Rotate(sibling, farLink, nearLink);
            sibling = (node->mParent->*farLink)();
        }
        sibling->mColor = node->mParent->mColor;
        node->mParent->mColor = 0;
        (sibling->*farLink)()->mColor = 0;
        Rotate(node->mParent, nearLink, farLink);
        node = mRoot;
    }
}

// Repairs the red-black tree after removal and blackens the final node.
void DatabaseNodeTree::FixRemoval(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mColor == 0) {
        if (node == node->mParent->mLeft)
            FixRemovalSide(node, lbl_805B424C, lbl_805B4244);
        else
            FixRemovalSide(node, lbl_805B4244, lbl_805B424C);
    }
    node->mColor = 0;
}

// Erases a key and copies its successor's key and attachments if both children exist.
void DatabaseNodeTree::Erase(int key)
{
    DatabaseTreeNode* entry = FindNode(key);
    if (entry == &lbl_8061932C)
        return;

    DatabaseTreeNode* replacement;
    if (entry->mLeft == &lbl_8061932C || entry->mRight == &lbl_8061932C) {
        replacement = entry;
    } else {
        replacement = entry->mRight;
        while (replacement->mLeft != &lbl_8061932C)
            replacement = replacement->mLeft;
    }

    DatabaseTreeNode* child;
    if (replacement->mLeft != &lbl_8061932C)
        child = replacement->mLeft;
    else
        child = replacement->mRight;

    child->mParent = replacement->mParent;
    if (replacement->mParent != &lbl_8061932C) {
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

    if (replacement->mColor == 0)
        FixRemoval(child);
    if (replacement == mLastFound)
        mLastFound = &lbl_8061932C;
    if (replacement != &lbl_8061932C)
        ReleaseNode(replacement);
}

// Erases the node for the supplied key and releases its attachments.
void cDatabaseTableManager::EraseTreeNode(int key)
{
    mNodeTreeOwner->EraseNode(key);
}

extern "C" unsigned int fn_800734D4(cDatabaseTableManager* manager, unsigned int sections);
extern "C" void fn_800759F8(cDatabaseTableManager* manager, int row);
extern "C" int fn_8007DA34(const cDatabaseTableManager* manager, int slot);
extern "C" void fn_8009010C();
extern "C" void fn_80090164();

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
        fn_8009010C();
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
        fn_80090164();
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
    if ((*size = fn_800734D4(this, sections)) != 0) {
        int heap = GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x100;
        scratch = new ((cMemHeap*)heap) char[*size];
    }
    return scratch;
}

// Reads a field by row from one of the five auxiliary indexes.
int cDatabaseTableManager::ReadAuxiliarySlotIntByRow(int field, unsigned int row, int slot) const
{
    if (slot <= 4)
        return mAuxiliarySlots[slot]->ReadInt(field, row);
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
        if (fn_8007DA34(this, slot) == row)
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
    fn_800759F8(this, row);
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

#include "common/database/ingamedata/backend.cpp"
#include "common/database/ingamedata/ingamestate.cpp"
#include "common/database/gamesettings.cpp"
#include "common/database/ingamedata/pitchlog.cpp"
#include "common/database/ingamedata/ingameteam.cpp"
#include "common/database/season.cpp"
#include "common/database/highscores.cpp"
