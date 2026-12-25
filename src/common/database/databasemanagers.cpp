// databasemanagers.cpp: the tables of the managers, who they are and how they rate. The path and the
// names are ours (evidence.tsv).
#include "common/database/databasedescriptorops.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasepacking.h"
#include "common/calendar.h"
#include "gamelib/gamelib.h"
#include "common/database/namelist.h"
#include "common/database/staff.h"

// The columns of a manager, and the ones with text.
const char* gManagerColumns[22] = {
    "manager_birthday", "manager_audioid", "manager_standard_nl", "manager_height", "manager_weight",
    "manager_jerseynum", "manager_face", "manager_face2004style", "manager_boneprofile",
    "manager_skintone", "manager_bodytype", "manager_hairstyle", "manager_haircolour",
    "manager_facialhair", "manager_reallife", "manager_salary", "manager_contractlen",
    "manager_loadeddb_nl", "manager_hitting", "manager_baserunning", "manager_fielding",
    "manager_pitching",
};
const char* gManagerTextColumns[2] = {
    "first_name", "last_name",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseWideRowIndex::DatabaseWideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The columns that are worked out from the others.
static float (DatabaseWideRowIndex::*const gManagerRates[6])(unsigned int) = {
    &DatabaseWideRowIndex::ReadField3WithOffset,
    &DatabaseWideRowIndex::ReadField4WithOffset,
    &DatabaseWideRowIndex::ReadDateMonth,
    &DatabaseWideRowIndex::ReadDateYear,
    &DatabaseWideRowIndex::ReadDateDay,
    &DatabaseWideRowIndex::ReadSalary,
};

// Selects the native conversion for a numeric field.
float DatabaseWideRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gManagerRates[field])(row);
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

// The room for each of the two names, with the zero at the end.
static const int gManagerTextSizes[2] = {
    12, 15,
};

// Limits the stored string to its field capacity and writes the terminator.
void DatabaseWideRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;

    if (length <= 0)
        length = strlen(text);
    int limit = gManagerTextSizes[field] - 1;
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

// Transfers the backing rows after the common index fields.
void DatabaseWideRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseCompactRowIndex::DatabaseCompactRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) DatabaseCompactIndexRow[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// This row format supplies the default for floating-point columns.
float DatabaseCompactRowIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
    return value;
}

// The compact integer write hook leaves the record intact.
void DatabaseCompactRowIndex::WriteInt(int, unsigned int, int)
{
}

// The compact index has no writable text field.
void DatabaseCompactRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Transfers the backing rows after the common index fields.
void DatabaseCompactRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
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

// Makes up a manager from a compact row: the date of birth, the looks, the pay and the ratings all come
// from the same two numbers, so a row always gives the same person. A height is kept less 48 inches and
// a weight less 100 pounds: these are 5'9" to 6'4" and 180 to 215 pounds.
DatabaseWideRowIndex::Row* UnpackDatabaseTable0Row(DatabaseWideRowIndex::Row* destination,
                                                   const DatabaseCompactIndexRow* source)
{
    MEM_clear(destination, sizeof(*destination));
    PickName(destination->mFirstText, gManagerTextSizes[0], source->mFields.mMoreTraits >> 19 & 0x3FF,
             destination->mSecondText, gManagerTextSizes[1], source->mFields.mMoreTraits >> 8 & 0x3FF);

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

// Replaces the stored row with the supplied eight-byte record.
DatabaseCompactIndexRow& DatabaseCompactIndexRow::CopyFrom(const DatabaseCompactIndexRow& other)
{
    MEM_copy(this, &other, sizeof(*this));
    return *this;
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
