// databaseindex.cpp: the rows of a table: how they are found by their keys and filled from the text
// files on the disc. The path is ours (evidence.tsv).
#include "common/database/databaseindex.h"

#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/deleteandclear.h"
#include "gamelib/corelib/hashtable.h"
#include "realcore/realsystem/synctask.h"
#include "gc/exception/gameloop.h"
#include "gamelib/gamelib.h"

#include <stdlib.h>
#include <string.h>

// Reading text (gamelib): how many characters come before the next stop, and a number in hexadecimal.
int GetTokenLength(const char* text, char stop);
unsigned int ReadHexNumber(const char* text, int length);

// The most columns a table can have in its text file, and what a column can hold.
enum { MAX_TEXT_COLUMNS = 128, MAX_TEXT_PATH = 272, ROWS_PER_TURN_LOADING = 500 };
enum {
    COLUMN_INT = 0,
    COLUMN_TEXT = 3
};

extern "C" cHashTable* fn_8052AE7C(cHashTable* hash);

// The type of a column by its name, or -1 for a name that no table has.
inline int GetColumnType(const char* name, int length)
{
    int type, column;
    return gColumns->FindValues(type, column, name, length) ? type : -1;
}

// The number of a column in its table by its name, or -1.
inline int GetColumn(const char* name, int length)
{
    int type, column;
    return gColumns->FindValues(type, column, name, length) ? column : -1;
}

// The games that are on.
cGameSettingsStore* gGameStore = 0;

// Makes the scorekeepers of the two games that can be on, and what both know about the park.
void cGameSettingsStore::Create()
{
    if (!gGameStore)
        gGameStore = new ((cMemHeap*)0) cGameSettingsStore;
}

// Deletes the scorekeepers.
void cGameSettingsStore::Destroy()
{
    DELETE_AND_CLEAR(gGameStore);
}

// The pitches are logged for the first game.
cGameSettingsStore::cGameSettingsStore()
{
    mConditions = new ((cMemHeap*)0) cGameConditions;
    for (int i = 0; i < 2; ++i)
        mGames[i] = new ((cMemHeap*)0) cBackend(mConditions);
    mConditions->mPitchLog->mBackend = mGames[0];
}

// Deletes the scorekeepers and then the conditions they share.
cGameSettingsStore::~cGameSettingsStore()
{
    for (int i = 0; i < 2; ++i)
        DELETE_AND_CLEAR(mGames[i]);
    DELETE_AND_CLEAR(mConditions);
}

// The columns of a batter's career.
const char* gBatCareerColumns[7] = {
    "batcareerstats_g", "batcareerstats_ab", "batcareerstats_h", "batcareerstats_hr", "batcareerstats_rbi",
    "batcareerstats_r", "batcareerstats_sb",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryTailRow16Index::DatabaseAuxiliaryTailRow16Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Pitch");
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

// The column that is worked out from the others: the batting average.
static float (DatabaseAuxiliaryTailRow16Index::*const gBatCareerRates[1])(unsigned int) = {
    &DatabaseAuxiliaryTailRow16Index::ReadIntegerColumn2PerColumn1,
};

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryTailRow16Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gBatCareerRates[field])(row);
    return value;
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

// Divides column 2 by column 1, using zero when column 1 is zero.
float DatabaseAuxiliaryTailRow16Index::ReadIntegerColumn2PerColumn1(unsigned int row)
{
    float divisor = ReadInt(1, row);
    float numerator = ReadInt(2, row);
    float ratio = divisor != 0.0f ? numerator / divisor : 0.0f;
    return ratio;
}

// Transfers the fixed backing rows after the common index state.
void DatabaseAuxiliaryTailRow16Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, 3250 * sizeof(Row));
}

// The columns of all tables by their names, made with the first table, and how many tables have been
// made. The count only goes up, and nothing else reads it.
cHashTable* gColumns = 0;
unsigned int gNumColumnUsers = 0;
// What a column without text gives.
const char* gEmptyText = "";

// Borrows the row lookup and initializes the shared column dictionary on first use.
cDatabaseIndex::cDatabaseIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : mLookup(lookup),
      mFallbackKey(0),
      mChecksum(0),
      mRowCapacity(rowCount)
{
    strcpy(mSourceName, sourceName);
    if (!gColumns) {
        cHashTable* storage = (cHashTable*)operator new(sizeof(cHashTable), (cMemHeap*)0);
        gColumns = fn_8052AE7C(storage);
    }
    ++gNumColumnUsers;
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

// The key of a row of the table, or 0 when there is no such row.
unsigned int cDatabaseIndex::GetRowKey(int row) const
{
    unsigned int key = 0;
    int first = -1;
    int second = -1;
    int i = 0;
    int count = mLookup->GetCount();
    for (i = 0; i < count; ++i) {
        mLookup->GetValues(first, second, i);
        if (first == row) {
            key = mLookup->GetKeyAt(i);
            break;
        }
    }
    return key;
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

// Fills the table from its text file. The first line names the columns, each after a space and before
// a comma, and ends with a semicolon. A row is its key, in hexadecimal, and a value for each column,
// written the same way. The row of a key that the table has already is written over.
void cDatabaseIndex::LoadFromText()
{
    if (strlen(mSourceName) == 0 || CalculateChecksum() == mChecksum)
        return;

    ClearRows();
    char path[MAX_TEXT_PATH];
    strcpy(path, mSourceName);
    int length = 0;
    char* text = (char*)LoadResource(path, 0x100, 4, &length);
    ReportDebugMessage("Data ptr value is 0x%08X", text);
    char* end = text + length;
    ReportDebugMessage(" End of file is 0x%08X\n", end);
    if (text && length > 0) {
        int columns[MAX_TEXT_COLUMNS];
        int types[MAX_TEXT_COLUMNS];
        char* position = text;
        int columnCount = 0;
        while (*position != ';') {
            while (*position != ' ')
                ++position;
            ++position;
            int size = GetTokenLength(position, ',');
            if (size > 0) {
                types[columnCount] = GetColumnType(position, size);
                columns[columnCount] = GetColumn(position, size);
                position += size + 1;
                ++columnCount;
            } else {
                ++position;
            }
        }
        char next = *position;
        while (position < end && !(next >= '0' && next <= '9') && next != '-')
            next = *++position;

        // The second number that is kept with a key, which nothing uses here.
        int unused = 0;
        int row = -1;
        while (position < end) {
            row = -1;
            unsigned int key = ReadHexNumber(position, 0);
            if (key != 0) {
                while (*position != ',')
                    ++position;
                ++position;
                if (!mLookup->FindValues(row, unused, key)) {
                    row = mLookup->GetCount();
                    mLookup->SetEntry(row, row, key);
                }
                if (row % ROWS_PER_TURN_LOADING == 0)
                    SYNCTASK_run(0);
                int column = 0;
                while (*position != ';') {
                    while (*position != ' ' && *position != ',')
                        ++position;
                    ++position;
                    if (column < columnCount) {
                        switch (types[column]) {
                        case COLUMN_INT: {
                            int value = atoi(position);
                            WriteInt(columns[column], row, value);
                            break;
                        }
                        case COLUMN_TEXT: {
                            int size = GetTokenLength(position, ',');
                            if (size > 0)
                                WriteText(columns[column], row, position, size);
                            else
                                WriteText(columns[column], row, "", 0);
                            break;
                        }
                        }
                    }
                    ++column;
                    while (*position != ',')
                        ++position;
                    ++position;
                }
            }
            next = *position;
            while (position < end && !(next >= '0' && next <= '9') && next != '-')
                next = *++position;
        }
    }
    mChecksum = CalculateChecksum();
    ReleaseResourceArchiveBuffer(text, 4);
}

// Transfers the fallback key and refreshes the checksum while reading the index.
void cDatabaseIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mFallbackKey, sizeof(mFallbackKey));
    if (transfer.GetMode() == 0)
        mChecksum = CalculateChecksum();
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

// The number that a text about a player is picked by. It is his key, so he always gets the same one.
unsigned int GetPlayerTextSeed(unsigned int playerID)
{
    return playerID;
}

// The same for what a player, a coach, a scout or a trainer asks for in a contract.
unsigned int GetDemandSeed(unsigned int person)
{
    return person;
}

// The same for the goals that an owner sets.
unsigned int GetGoalSeed(unsigned int organization)
{
    return organization;
}
