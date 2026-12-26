// databasepackedrows.cpp: another of the database's tables, whose columns are packed into bits: how the
// game reads and writes them by number, and how a row is saved. The path and the names are ours
// (evidence.tsv).
#include "common/database/databasedescriptorops.h"
#include "common/database/databasecolumns.h"
#include "gamelib/gamelib.h"

// The columns of a fielder's statistics: putouts, errors and assists.
const char* gFieldStatColumns[3] = {
    "fieldstat_po", "fieldstat_e", "fieldstat_a",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedPackedRowIndex::DatabaseExtendedPackedRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Field");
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

// The columns that are worked out from the others: chances and the fielding percentage.
static float (DatabaseExtendedPackedRowIndex::*const gFieldRates[2])(unsigned int) = {
    &DatabaseExtendedPackedRowIndex::SumIntegerColumns021,
    &DatabaseExtendedPackedRowIndex::ReadIntegerColumn02Share,
};

// Reads a floating column using its registered row accessor.
float DatabaseExtendedPackedRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gFieldRates[field])(row);
    return value;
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

// Transfers the backing rows after the common index fields.
void DatabaseExtendedPackedRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}
