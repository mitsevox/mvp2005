#include "common/database/databaseindex.h"
#include "common/database/databaserows.h"
#include "realcore/realmem.h"
#include "common/database/databasedescriptorops.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"

#include <string.h>

// Clears an allocated compact row without changing its key.
void DatabaseTable1StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable1StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable1StorageRow* DatabaseTable1StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable1StorageRow& DatabaseTable1StorageRow::CopyFrom(const DatabaseTable1StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable1StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable2StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable2StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable2StorageRow* DatabaseTable2StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable2StorageRow& DatabaseTable2StorageRow::CopyFrom(const DatabaseTable2StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable2StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable3StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable3StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable3StorageRow* DatabaseTable3StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable3StorageRow& DatabaseTable3StorageRow::CopyFrom(const DatabaseTable3StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable3StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears an allocated compact row without changing its key.
void DatabaseTable4StorageIndex::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(mRows[row]));
}

// Transfers the base index followed by its compact rows.
void DatabaseTable4StorageIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Returns the selected compact row for writing.
DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row)
{
    return &mRows[row];
}

// Returns the selected compact row for reading.
const DatabaseTable4StorageRow* DatabaseTable4StorageIndex::GetRow(unsigned int row) const
{
    return &mRows[row];
}

// Copies the complete compact row into this record.
DatabaseTable4StorageRow& DatabaseTable4StorageRow::CopyFrom(const DatabaseTable4StorageRow& source)
{
    MEM_copy(this, &source, sizeof(*this));
    return *this;
}

// Checksums the index object itself.
unsigned int DatabaseTable4StorageIndex::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable1StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable1StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable1StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable1StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable2StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable2StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable2StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable2StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable3StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable3StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable3StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable3StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// Returns the default upper bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMaximum(int)
{
    return 0;
}

// Returns the default lower bound for unexposed fields.
int DatabaseTable4StorageIndex::GetFieldMinimum(int)
{
    return 0;
}

// Returns the default value for scalar integer reads.
int DatabaseTable4StorageIndex::ReadInt(int, unsigned int)
{
    return 0;
}

// Returns the caller's text buffer unchanged.
char* DatabaseTable4StorageIndex::ReadText(int, unsigned int, char* output)
{
    return output;
}

// Returns the default value for scalar floating-point reads.
float DatabaseTable4StorageIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

typedef float (DatabaseTable1Index::*Table1FloatReader)(unsigned int row);
typedef float (DatabaseTable2Index::*Table2FloatReader)(unsigned int row);
extern const Table1FloatReader lbl_8060130C[6];
extern const Table2FloatReader lbl_80601344[6];
extern const int lbl_8060133C[2];
extern const int lbl_80601374[2];

// Clears the entire packed record if the row is allocated.
void DatabaseTable1Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads an unsigned packed column, with zero for an unavailable row or column.
int DatabaseTable1Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mColumn0;
            break;
        case 1:
            value = mRows[row].mColumn1;
            break;
        case 2:
            value = mRows[row].mColumn2;
            break;
        case 3:
            value = mRows[row].mColumn3;
            break;
        case 4:
            value = mRows[row].mColumn4;
            break;
        case 5:
            value = mRows[row].mColumn5;
            break;
        case 6:
            value = mRows[row].mColumn6;
            break;
        case 7:
            value = mRows[row].mColumn7;
            break;
        case 8:
            value = mRows[row].mColumn8;
            break;
        case 9:
            value = mRows[row].mColumn9;
            break;
        case 10:
            value = mRows[row].mColumn10;
            break;
        case 11:
            value = mRows[row].mColumn11;
            break;
        case 12:
            value = mRows[row].mColumn12;
            break;
        case 13:
            value = mRows[row].mColumn13;
            break;
        case 14:
            value = mRows[row].mColumn14;
            break;
        case 15:
            value = mRows[row].mColumn15;
            break;
        case 16:
            value = mRows[row].mColumn16;
            break;
        }
    }
    return value;
}

// Copies either text column when the row exists and returns the original output.
char* DatabaseTable1Index::ReadText(int field, unsigned int row, char* output)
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

// Invokes the registered conversion for the selected floating-point column.
float DatabaseTable1Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_8060130C[field])(row);
    return value;
}

// Clips the text length to the selected column's storage and terminates the copy.
void DatabaseTable1Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    int maxLength = lbl_8060133C[field] - 1;
    if (length > maxLength)
        length = maxLength;
    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = '\0';
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = '\0';
        break;
    }
}

// Transfers the base index before its contiguous backing records.
void DatabaseTable1Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the complete native index object without following its pointers.
unsigned int DatabaseTable1Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears the entire packed record if the row is allocated.
void DatabaseTable2Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads an unsigned packed column, with zero for an unavailable row or column.
int DatabaseTable2Index::ReadInt(int field, unsigned int row)
{
    int value = 0;
    if (row < GetRowCapacity()) {
        switch ((unsigned int)field) {
        case 0:
            value = mRows[row].mColumn0;
            break;
        case 1:
            value = mRows[row].mColumn1;
            break;
        case 2:
            value = mRows[row].mColumn2;
            break;
        case 3:
            value = mRows[row].mColumn3;
            break;
        case 4:
            value = mRows[row].mColumn4;
            break;
        case 5:
            value = mRows[row].mColumn5;
            break;
        case 6:
            value = mRows[row].mColumn6;
            break;
        case 7:
            value = mRows[row].mColumn7;
            break;
        case 8:
            value = mRows[row].mColumn8;
            break;
        case 9:
            value = mRows[row].mColumn9;
            break;
        case 10:
            value = mRows[row].mColumn10;
            break;
        case 11:
            value = mRows[row].mColumn11;
            break;
        case 12:
            value = mRows[row].mColumn12;
            break;
        case 13:
            value = mRows[row].mColumn13;
            break;
        case 14:
            value = mRows[row].mColumn14;
            break;
        case 15:
            value = mRows[row].mColumn15;
            break;
        case 16:
            value = mRows[row].mColumn16;
            break;
        case 17:
            value = mRows[row].mColumn17;
            break;
        }
    }
    return value;
}

// Copies either text column when the row exists and returns the original output.
char* DatabaseTable2Index::ReadText(int field, unsigned int row, char* output)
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

// Invokes the registered conversion for the selected floating-point column.
float DatabaseTable2Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_80601344[field])(row);
    return value;
}

// Clips the text length to the selected column's storage and terminates the copy.
void DatabaseTable2Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    int maxLength = lbl_80601374[field] - 1;
    if (length > maxLength)
        length = maxLength;
    switch (field) {
    case 0:
        strncpy(mRows[row].mFirstText, text, length);
        mRows[row].mFirstText[length] = '\0';
        break;
    case 1:
        strncpy(mRows[row].mSecondText, text, length);
        mRows[row].mSecondText[length] = '\0';
        break;
    }
}

// Transfers the base index before its contiguous backing records.
void DatabaseTable2Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the complete native index object without following its pointers.
unsigned int DatabaseTable2Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

typedef float (DatabaseTable3Index::*Table3FloatReader)(unsigned int row);
extern const Table3FloatReader lbl_806015A8[6];
extern const int lbl_806015D8[2];

// Clears one existing row when its ordinal is in range.
void DatabaseTable3Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads the selected unsigned packed field when the row exists.
int DatabaseTable3Index::ReadInt(int field, unsigned int row)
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
        }
    }
    return value;
}

// Copies the requested text field to the caller's buffer.
char* DatabaseTable3Index::ReadText(int field, unsigned int row, char* output)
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

// Reads a floating field through its native accessor.
float DatabaseTable3Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_806015A8[field])(row);
    return value;
}

// Stores a packed integer field within its recorded range.
void DatabaseTable3Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 14:
        mRows[row].mField14 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    }
}

// Copies the requested text field up to its capacity and terminates it.
void DatabaseTable3Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row < GetRowCapacity()) {
        if (length <= 0)
            length = strlen(text);
        int limit = lbl_806015D8[field] - 1;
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
}

// Transfers the primary table's rows after the common index fields.
void DatabaseTable3Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseTable3Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

typedef float (DatabaseTable4Index::*Table4FloatReader)(unsigned int row);
extern const Table4FloatReader lbl_80602274[6];
extern const int lbl_806022A4[2];

// Clears one existing row when its ordinal is in range.
void DatabaseTable4Index::ClearRow(unsigned int row)
{
    if (row < GetRowCapacity())
        MEM_clear(&mRows[row], sizeof(*mRows));
}

// Reads the selected unsigned packed field when the row exists.
int DatabaseTable4Index::ReadInt(int field, unsigned int row)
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

// Copies the requested text field to the caller's buffer.
char* DatabaseTable4Index::ReadText(int field, unsigned int row, char* output)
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

// Reads a floating field through its native accessor.
float DatabaseTable4Index::ReadFloat(int field, unsigned int row)
{
    float value = (this->*lbl_80602274[field])(row);
    return value;
}

// Stores a packed integer field within its recorded range.
void DatabaseTable4Index::WriteInt(int field, unsigned int row, int value)
{
    if (row >= GetRowCapacity())
        return;
    switch ((unsigned int)field) {
    case 0:
        mRows[row].mField0 = value > 65535 ? 65535 : value < 0 ? 0 : value;
        break;
    case 1:
        mRows[row].mField1 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 2:
        mRows[row].mField2 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 3:
        mRows[row].mField3 = value > 127 ? 127 : value < 0 ? 0 : value;
        break;
    case 4:
        mRows[row].mField4 = value > 63 ? 63 : value < 0 ? 0 : value;
        break;
    case 5:
        mRows[row].mField5 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 6:
        mRows[row].mField6 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 7:
        mRows[row].mField7 = value > 1 ? 1 : value < 0 ? 0 : value;
        break;
    case 8:
        mRows[row].mField8 = value > 255 ? 255 : value < 0 ? 0 : value;
        break;
    case 9:
        mRows[row].mField9 = value > 7 ? 7 : value < 0 ? 0 : value;
        break;
    case 10:
        mRows[row].mField10 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 11:
        mRows[row].mField11 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 12:
        mRows[row].mField12 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    case 13:
        mRows[row].mField13 = value > 100 ? 100 : value < 0 ? 0 : value;
        break;
    }
}

// Copies the requested text field up to its capacity and terminates it.
void DatabaseTable4Index::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row < GetRowCapacity()) {
        if (length <= 0)
            length = strlen(text);
        int limit = lbl_806022A4[field] - 1;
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
}

// Transfers the primary table's rows after the common index fields.
void DatabaseTable4Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Checksums the native index object without following the row pointer.
unsigned int DatabaseTable4Index::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// Clears the three tail words without touching the following field.
extern "C" void IndexedRowClearTailWords(DatabaseIndexedRow* row)
{
    MEM_clear(row->mTailWords, sizeof(row->mTailWords));
}

// Returns the first matching backing word's index, or minus one on a miss.
extern "C" int IndexedRowFindBackingWord(const DatabaseIndexedRow* row, unsigned int word)
{
    int result = -1;
    for (unsigned int index = 0; index < row->mWordCount; ++index) {
        const unsigned int* wordAtIndex = &row->mWords[index];
        if (word == *wordAtIndex) {
            result = index;
            break;
        }
    }
    return result;
}

// Stores a word in the first vacant tail position.
extern "C" int IndexedRowAppendTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0) {
            row->mTailWords[index] = word;
            return 1;
        }
    }
    return 0;
}

// Removes the first matching tail word and closes the gap.
extern "C" void IndexedRowRemoveTailWord(DatabaseIndexedRow* row, unsigned int word)
{
    int found = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            found = 1;
        if (found) {
            if (index == 2)
                row->mTailWords[index] = 0;
            else
                row->mTailWords[index] = row->mTailWords[index + 1];
        }
    }
}

// Counts occupied tail positions from the front.
extern "C" unsigned int IndexedRowCountTailWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == 0)
            break;
        ++count;
    }
    return count;
}

// Checks all three tail positions for the requested word.
extern "C" int IndexedRowHasTailWord(const DatabaseIndexedRow* row, unsigned int word)
{
    for (unsigned int index = 0; index < 3; ++index) {
        if (row->mTailWords[index] == word)
            return 1;
    }
    return 0;
}

// Stores both words in the first vacant pair of the selected group.
extern "C" int IndexedRowAppendPair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord, unsigned int secondWord)
{
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0) {
            row->mPairs[group][index].mFirst = firstWord;
            row->mPairs[group][index].mSecond = secondWord;
            return 1;
        }
    }
    return 0;
}

// Removes the first pair whose first word matches and closes the gap.
extern "C" void IndexedRowRemovePair(DatabaseIndexedRow* row, unsigned int group, unsigned int firstWord)
{
    int found = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == firstWord)
            found = 1;
        if (found) {
            if (index == 1) {
                row->mPairs[group][index].mFirst = 0;
                row->mPairs[group][index].mSecond = 0;
            } else {
                row->mPairs[group][index].mFirst = row->mPairs[group][index + 1].mFirst;
                row->mPairs[group][index].mSecond = row->mPairs[group][index + 1].mSecond;
            }
        }
    }
}

// Counts occupied pairs from the front of the selected group.
extern "C" unsigned int IndexedRowCountPairs(const DatabaseIndexedRow* row, unsigned int group)
{
    unsigned int count = 0;
    for (unsigned int index = 0; index < 2; ++index) {
        if (row->mPairs[group][index].mFirst == 0)
            break;
        ++count;
    }
    return count;
}

// Counts slots that hold a backing word index in the five-byte sequence.
extern "C" unsigned int DatabaseIndexedRowCountSequenceWords(const DatabaseIndexedRow* row)
{
    unsigned int count = 0;
    for (unsigned int position = 0; position < 5; ++position) {
        if (row->mSequenceIndexes[position] != 0xFF)
            ++count;
    }
    return count;
}

// Reads a sequence slot, including the unused-slot marker.
extern "C" unsigned int DatabaseIndexedRowGetSequenceIndex(const DatabaseIndexedRow* row, unsigned int position)
{
    return row->mSequenceIndexes[position];
}

// Returns the sequence cursor to the first slot.
extern "C" void DatabaseIndexedRowResetSequenceCursor(DatabaseIndexedRow* row)
{
    row->mSequencePosition = 0;
}

// Returns the signed scan bound for the first packed list.
extern "C" int CountDatabaseIndexedRowFirstListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[0].mCount;
}

// Returns the signed scan bound for the second packed list.
extern "C" int CountDatabaseIndexedRowSecondListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[1].mCount;
}

// Returns the signed scan bound for the third packed list.
extern "C" int CountDatabaseIndexedRowThirdListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[2].mCount;
}

// Returns the signed scan bound for the fourth packed list.
extern "C" int CountDatabaseIndexedRowFourthListWords(const DatabaseIndexedRow* row)
{
    return row->mLists[3].mCount;
}

// Stores a backing-word index in the selected section position.
extern "C" void SetDatabaseIndexedRowSectionIndex(DatabaseIndexedRow* row, unsigned int section,
                                                  unsigned int position, unsigned char index)
{
    row->mSections[section].mIndexes[position] = index;
}

// Clears the tag and both sections.
extern "C" void ClearDatabaseLinkRow(DatabaseLinkRow* row)
{
    row->mTag = 0;
    MEM_clear(row->mSections, sizeof(row->mSections));
}

// Appends a section word when a slot is available.
extern "C" void AppendDatabaseLinkSectionWord(DatabaseLinkRow* row, unsigned int section,
                                              unsigned int word)
{
    if (row->mSections[section].mCount < 3) {
        row->mSections[section].mWords[row->mSections[section].mCount] = word;
        ++row->mSections[section].mCount;
    }
}

// Counts the words in the selected section.
extern "C" unsigned int CountDatabaseLinkSectionWords(const DatabaseLinkRow* row, unsigned int section)
{
    return row->mSections[section].mCount;
}

// An absent word returns zero.
extern "C" unsigned int GetDatabaseLinkSectionWord(const DatabaseLinkRow* row, unsigned int section,
                                                    unsigned int index)
{
    unsigned int word = 0;
    if (index < row->mSections[section].mCount)
        word = row->mSections[section].mWords[index];
    return word;
}

// Returns the key associated with the selected section.
extern "C" unsigned int GetDatabaseLinkSectionKey(const DatabaseLinkRow* row, int section)
{
    unsigned int key = 0;
    if (section < 2)
        key = row->mSections[section].mKey;
    return key;
}

// Transfers the section data before the tag.
extern "C" void TransferDatabaseLinkRow(DatabaseLinkRow* row, char*& cursor, DatabaseBufferTransfer& transfer)
{
    for (unsigned int section = 0; section < 2; ++section)
        transfer.TransferBytes(cursor, &row->mSections[section], sizeof(row->mSections[section]));
    transfer.TransferBytes(cursor, &row->mTag, sizeof(row->mTag));
}

// An absent row has no section words.
extern "C" unsigned int CountDatabaseLinkRowSectionWords(const DatabaseLinkStore* store, unsigned int row,
                                                         unsigned int section)
{
    unsigned int count = 0;
    if (row < store->mLinkCount)
        count = CountDatabaseLinkSectionWords(&store->mRows[row], section);
    return count;
}

// An absent row or section word returns zero.
extern "C" unsigned int GetDatabaseLinkRowSectionWord(const DatabaseLinkStore* store, unsigned int row,
                                                       unsigned int section, unsigned int index)
{
    unsigned int word = 0;
    if (row < store->mLinkCount)
        word = GetDatabaseLinkSectionWord(&store->mRows[row], section, index);
    return word;
}

// An absent row returns a zero tag.
extern "C" unsigned int GetDatabaseLinkRowTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mLinkCount)
        tag = store->mRows[row].mTag;
    return tag;
}

// Leaves all three caller outputs intact when the row is absent.
extern "C" void ReadDatabaseLinkRowKeysAndTag(const DatabaseLinkStore* store, unsigned int row,
                                              unsigned int* firstWord, unsigned int* secondWord, unsigned short* tag)
{
    if (row < store->mLinkCount) {
        *firstWord = GetDatabaseLinkSectionKey(&store->mRows[row], 0);
        *secondWord = GetDatabaseLinkSectionKey(&store->mRows[row], 1);
        *tag = store->mRows[row].mTag;
    }
}

// Reads a word from the fixed row grid.
extern "C" unsigned int ReadDatabasePayloadRowWord(const DatabasePayloadStore* store, int,
                                                    unsigned int row, unsigned char field)
{
    return store->GetRowArray()->mWords[row][field];
}

// Writes a word in the fixed row grid.
extern "C" void WriteDatabasePayloadRowWord(DatabasePayloadStore* store, int, unsigned int row,
                                            unsigned char field, unsigned int word)
{
    store->GetRowArray()->mWords[row][field] = word;
}

// Extracts the high flag from the packed status word.
extern "C" unsigned int GetDatabasePayloadHighFlag(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mHighFlag;
}

// Counts active entries using the packed status word.
extern "C" unsigned int CountDatabasePayloadEntries(const DatabasePayloadStore* store, int)
{
    return store->GetRowArray()->mEntryCount;
}

// Reads the first entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFirstWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFirstWord;
}

// Reads the second entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntrySecondWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mSecondWord;
}

// Reads the signed third entry word.
extern "C" int GetDatabasePayloadEntryThirdWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mThirdWord;
}

// Reads the signed fourth entry word.
extern "C" int GetDatabasePayloadEntryFourthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFourthWord;
}

// Reads the fifth entry word at the supplied index.
extern "C" unsigned int GetDatabasePayloadEntryFifthWord(const DatabasePayloadStore* store, int, unsigned int entry)
{
    return store->GetRowArray()->mEntries[entry].mFifthWord;
}

extern "C" void fn_8052E5FC(DatabasePayloadRow* row);
extern "C" void fn_8052E560(DatabasePayloadRow* row, unsigned int firstWord, unsigned int secondWord,
                           int thirdWord, unsigned int fifthWord, int fourthWord);

// Resets the entry list at the backing row.
extern "C" void ResetDatabasePayloadEntries(DatabasePayloadStore* store, int)
{
    fn_8052E5FC(store->GetRowArray());
}

// Appends the supplied five words through the bounded row operation.
extern "C" void AppendDatabasePayloadEntry(DatabasePayloadStore* store, int, unsigned int firstWord,
                                            unsigned int secondWord, int thirdWord, unsigned int fifthWord,
                                            int fourthWord)
{
    fn_8052E560(store->GetRowArray(), firstWord, secondWord, thirdWord, fifthWord, fourthWord);
}


extern "C" void fn_8052E504(DatabasePayloadRow* row);

// Starts with an empty word grid and no active entries.
DatabasePayloadRow::DatabasePayloadRow()
    : mHighFlag(0), mEntryCount(0)
{
    fn_8052E504(this);
    fn_8052E5FC(this);
}

// Allocates the requested capacity and clears its contents through the row API.
DatabasePayloadStore::DatabasePayloadStore(unsigned int capacity)
    : mCapacity(capacity), mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabasePayloadRow[capacity];
    ClearRows();
}

// Releases the array owned by this store.
DatabasePayloadStore::~DatabasePayloadStore()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Clears all allocated rows while retaining the storage.
void DatabasePayloadStore::ClearRows()
{
    for (unsigned int row = 0; row < mCapacity; ++row)
        ClearRow(row);
}

// Clears both parts of an allocated payload row.
void DatabasePayloadStore::ClearRow(unsigned int row)
{
    if (row < mCapacity) {
        fn_8052E504(&mRows[row]);
        fn_8052E5FC(&mRows[row]);
    }
}

// Transfers the whole allocated row array through the byte cursor.
void DatabasePayloadStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, mRows, mCapacity * sizeof(*mRows));
}

// Computes the checksum over the store's fixed-size control object.
unsigned int DatabaseIndexedRowStore::CalculateChecksum() const
{
    return MEM_crc32(this, sizeof(*this));
}

// A missing key leaves the original negative index intact.
int DatabaseIndexedRowStore::FindRowIndex(unsigned int key) const
{
    int second = -1;
    int first = -1;
    mLookup->FindValues(first, second, key);
    return first;
}

extern "C" void fn_8053B548(DatabaseIndexedRow* row, int keepPairs);

// Backing storage belongs to the store; the row itself has no separate release.
DatabaseIndexedRow::~DatabaseIndexedRow()
{
}

// Releases the owned rows in array destruction order.
DatabaseIndexedRowStore::~DatabaseIndexedRowStore()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Transfers the live count and visits every allocated row with the same cursor.
void DatabaseIndexedRowStore::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    transfer.TransferBytes(cursor, &mCount, sizeof(mCount));
    for (unsigned int row = 0; row < mCapacity; ++row)
        mRows[row].Transfer(cursor, transfer);
}

// Clears the live rows and lookup while retaining their allocated capacity.
void DatabaseIndexedRowStore::ResetStorage()
{
    mLookup->ResetCount();
    mCount = 0;
    for (unsigned int row = 0; row < mCapacity; ++row)
        fn_8053B548(mRows + row, 0);
}

// Starts with an empty tag and two cleared sections.
DatabaseLinkRow::DatabaseLinkRow()
{
    ClearDatabaseLinkRow(this);
}

// Reads the second word of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid first-list row.
extern "C" unsigned int GetDatabaseFirstLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mFirstListCount) {
        const DatabaseLinkCompanionRow* entry = store->mFirstList + row;
        tag = entry->mTag;
    }
    return tag;
}

// Reads the second word of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListSecondWord(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int word = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        word = entry->mSecondWord;
    }
    return word;
}

// Reads the tag of a valid second-list row.
extern "C" unsigned int GetDatabaseSecondLinkListTag(const DatabaseLinkStore* store, unsigned int row)
{
    unsigned int tag = 0;
    if (row < store->mSecondListCount) {
        const DatabaseLinkCompanionRow* entry = store->mSecondList + row;
        tag = entry->mTag;
    }
    return tag;
}

extern const char lbl_805FE19C[];

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable1Index::DatabaseTable1Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable1Index::~DatabaseTable1Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable1StorageIndex::DatabaseTable1StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable1StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable1StorageIndex::~DatabaseTable1StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable2Index::DatabaseTable2Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable2Index::~DatabaseTable2Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable2StorageIndex::DatabaseTable2StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable2StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable2StorageIndex::~DatabaseTable2StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable3Index::DatabaseTable3Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable3Index::~DatabaseTable3Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable3StorageIndex::DatabaseTable3StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable3StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable3StorageIndex::~DatabaseTable3StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable4Index::DatabaseTable4Index(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable4Index::~DatabaseTable4Index()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Allocates and clears the index's backing rows, then sets the fallback key.
DatabaseTable4StorageIndex::DatabaseTable4StorageIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseTable4StorageRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey(lbl_805FE19C, lbl_805FE19C);
}

// Releases the owned rows before the base index is destroyed.
DatabaseTable4StorageIndex::~DatabaseTable4StorageIndex()
{
    if (mRows) {
        delete[] mRows;
        mRows = 0;
    }
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable1Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    case 15:
        bound = 100;
        break;
    case 16:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable1Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    case 15:
        bound = 0;
        break;
    case 16:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable2Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    case 15:
        bound = 100;
        break;
    case 16:
        bound = 100;
        break;
    case 17:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable2Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    case 15:
        bound = 0;
        break;
    case 16:
        bound = 0;
        break;
    case 17:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable3Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 100;
        break;
    case 11:
        bound = 100;
        break;
    case 12:
        bound = 100;
        break;
    case 13:
        bound = 100;
        break;
    case 14:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable3Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    case 14:
        bound = 0;
        break;
    }
    return bound;
}

// Reports the upper bound for this index's numbered integer fields.
int DatabaseTable4Index::GetFieldMaximum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 100;
        break;
    case 11:
        bound = 100;
        break;
    case 12:
        bound = 100;
        break;
    case 13:
        bound = 100;
        break;
    }
    return bound;
}

// Reports the lower bound for this index's numbered integer fields.
int DatabaseTable4Index::GetFieldMinimum(int field)
{
    int bound = 0;
    switch ((unsigned int)field) {
    case 0:
        bound = 0;
        break;
    case 1:
        bound = 0;
        break;
    case 2:
        bound = 0;
        break;
    case 3:
        bound = 0;
        break;
    case 4:
        bound = 0;
        break;
    case 5:
        bound = 0;
        break;
    case 6:
        bound = 0;
        break;
    case 7:
        bound = 0;
        break;
    case 8:
        bound = 0;
        break;
    case 9:
        bound = 0;
        break;
    case 10:
        bound = 0;
        break;
    case 11:
        bound = 0;
        break;
    case 12:
        bound = 0;
        break;
    case 13:
        bound = 0;
        break;
    }
    return bound;
}
