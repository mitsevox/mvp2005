// databaseextendedrows.cpp: two of the database's tables with small rows: how the game reads and writes
// their columns by number, and how a row is saved. The path and the names are ours (evidence.tsv).
#include "common/database/databasedescriptorops.h"
#include "common/database/databasecolumns.h"
#include "gamelib/gamelib.h"

// The columns of a batter's statistics: games, stolen bases, caught stealing and runs.
const char* gBatStatColumns[4] = {
    "batstat_g", "batstat_sb", "batstat_cs", "batstat_r",
};

// The columns of what a batter did against left-handed or right-handed pitchers.
const char* gSplitBatStatColumns[12] = {
    "lrbatstat_hr", "lrbatstat_rbi", "lrbatstat_1b", "lrbatstat_2b", "lrbatstat_3b", "lrbatstat_so",
    "lrbatstat_bb", "lrbatstat_ibb", "lrbatstat_sf", "lrbatstat_sh", "lrbatstat_hbp", "lrbatstat_tpa",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedByteRowIndex::DatabaseExtendedByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
}

// Releases the owned 4-byte backing rows before the base destructor runs.
DatabaseExtendedByteRowIndex::~DatabaseExtendedByteRowIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears the four-byte record of an allocated extended row.
void DatabaseExtendedByteRowIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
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

// The columns that are worked out from the others.
static float (DatabaseExtendedByteRowIndex::*const gBatRates[1])(unsigned int) = {
    &DatabaseExtendedByteRowIndex::ReadIntegerColumn1Share,
};

// Reads a floating column using its registered row accessor.
float DatabaseExtendedByteRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gBatRates[field])(row);
    return value;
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

// Transfers the backing rows after the common index fields.
void DatabaseExtendedByteRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedRow12Index::DatabaseExtendedRow12Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The averages that are worked out from the columns.
static float (DatabaseExtendedRow12Index::*const gSplitBatRates[8])(unsigned int) = {
    &DatabaseExtendedRow12Index::SumIntegerColumns2340,
    &DatabaseExtendedRow12Index::ReadRemainingIntegerColumn11,
    &DatabaseExtendedRow12Index::ReadSummedColumnRate,
    &DatabaseExtendedRow12Index::ReadCombinedColumnRate,
    &DatabaseExtendedRow12Index::ReadWeightedIntegerColumnSum,
    &DatabaseExtendedRow12Index::ReadWeightedColumnRate,
    &DatabaseExtendedRow12Index::SumRoundedColumnRates,
    &DatabaseExtendedRow12Index::SumIntegerColumns6And10,
};

// Reads a floating column using its registered row accessor.
float DatabaseExtendedRow12Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gSplitBatRates[field])(row);
    return value;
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

// Transfers the backing rows after the common index fields.
void DatabaseExtendedRow12Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}
