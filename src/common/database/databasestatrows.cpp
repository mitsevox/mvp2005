// databasestatrows.cpp: the tables of the players: who they are, how they rate and what they did in a
// season. The path and the names are ours (evidence.tsv).
#include "common/database/databasedescriptorops.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasepacking.h"
#include "common/database/ingamedata/gamerecordrows.h"
#include "common/calendar.h"
#include "gamelib/gamelib.h"

// While the debug menu sets it, every pitch scores the same.
extern bool gOverridePitchAttributes;

extern float gPitchAttributes;

// The columns of a pitcher's ratings.
const char* gPitchAttribColumns[28] = {
    "pitchattrib_stamina", "pitchattrib_pickoff", "pitchattrib_fastball_movement",
    "pitchattrib_fastball_description", "pitchattrib_fastball_control", "pitchattrib_fastball_velocity",
    "pitchattrib_pitch2_type", "pitchattrib_pitch2_movement", "pitchattrib_pitch2_description",
    "pitchattrib_pitch2_control", "pitchattrib_pitch2_velocity", "pitchattrib_pitch3_type",
    "pitchattrib_pitch3_movement", "pitchattrib_pitch3_description", "pitchattrib_pitch3_control",
    "pitchattrib_pitch3_velocity", "pitchattrib_pitch4_type", "pitchattrib_pitch4_movement",
    "pitchattrib_pitch4_description", "pitchattrib_pitch4_control", "pitchattrib_pitch4_velocity",
    "pitchattrib_pitch5_type", "pitchattrib_pitch5_movement", "pitchattrib_pitch5_description",
    "pitchattrib_pitch5_control", "pitchattrib_pitch5_velocity", "pitchattrib_pitcher_delivery",
    "pitchattrib_current_stamina_nl",
};

// Allocates and clears the backing rows and initializes the scoped fallback key.
DatabaseAuxiliaryMainRowIndex::DatabaseAuxiliaryMainRowIndex(const char* sourceName, cHashTable* lookup,
                                                           unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Player");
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

// The columns that are worked out from the others: how good each pitch is.
static float (DatabaseAuxiliaryMainRowIndex::*const gPitchScores[5])(unsigned int) = {
    &DatabaseAuxiliaryMainRowIndex::ReadFastballScore,
    &DatabaseAuxiliaryMainRowIndex::ReadPitch2Score,
    &DatabaseAuxiliaryMainRowIndex::ReadPitch3Score,
    &DatabaseAuxiliaryMainRowIndex::ReadPitch4Score,
    &DatabaseAuxiliaryMainRowIndex::ReadPitch5Score,
};

// Uses the registered auxiliary-row reader for the selected floating column.
float DatabaseAuxiliaryMainRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gPitchScores[field])(row);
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

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// The columns of a pitcher's career.
const char* gPitchCareerColumns[9] = {
    "pitchcareer_g", "pitchcareer_er", "pitchcareer_l", "pitchcareer_w", "pitchcareer_sv",
    "pitchcareer_bb", "pitchcareer_so", "pitchcareer_ip", "pitchcareer_pip",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryTailRowIndex::DatabaseAuxiliaryTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The column that is worked out from the others: the earned run average.
static float (DatabaseAuxiliaryTailRowIndex::*const gPitchCareerRates[1])(unsigned int) = {
    &DatabaseAuxiliaryTailRowIndex::ReadScaledColumn1Rate,
};

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryTailRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gPitchCareerRates[field])(row);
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

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryTailRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// The columns of a pitcher's statistics.
const char* gPitchStatColumns[14] = {
    "pitchstat_g", "pitchstat_ip", "pitchstat_pip", "pitchstat_w", "pitchstat_l", "pitchstat_r",
    "pitchstat_er", "pitchstat_sv", "pitchstat_blsv", "pitchstat_gs", "pitchstat_cg", "pitchstat_sho",
    "pitchstat_pk", "pitchstat_wp",
};

// The columns of what a pitcher did against left-handed or right-handed batters.
const char* gSplitPitchStatColumns[11] = {
    "lrpitchstat_bb", "lrpitchstat_ibb", "lrpitchstat_so", "lrpitchstat_hbp", "lrpitchstat_1b",
    "lrpitchstat_2b", "lrpitchstat_3b", "lrpitchstat_hr", "lrpitchstat_sf", "lrpitchstat_sh",
    "lrpitchstat_tpa",
};

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryPairRowIndex::DatabaseAuxiliaryPairRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The columns that are worked out from the others.
static float (DatabaseAuxiliaryPairRowIndex::*const gPitchRates[8])(unsigned int) = {
    &DatabaseAuxiliaryPairRowIndex::AccumulateWeightedIntegerColumns12,
    &DatabaseAuxiliaryPairRowIndex::ReadScaledColumn6Rate,
    &DatabaseAuxiliaryPairRowIndex::ReadIntegerColumn3Share,
    &DatabaseAuxiliaryPairRowIndex::ReadFloatColumn3,
    &DatabaseAuxiliaryPairRowIndex::SumIntegerColumns78,
    &DatabaseAuxiliaryPairRowIndex::ReadFloatColumn5,
    &DatabaseAuxiliaryPairRowIndex::ReadFloatColumn6,
    &DatabaseAuxiliaryPairRowIndex::ReadFloatColumn7,
};

// Evaluates a floating-point column for the selected row.
float DatabaseAuxiliaryPairRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gPitchRates[field])(row);
    return value;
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

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryPairRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseAuxiliaryGroupRowIndex::DatabaseAuxiliaryGroupRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The columns that are worked out from the others.
static float (DatabaseAuxiliaryGroupRowIndex::*const gSplitPitchRates[7])(unsigned int) = {
    &DatabaseAuxiliaryGroupRowIndex::SumIntegerColumns4567,
    &DatabaseAuxiliaryGroupRowIndex::ReadNonnegativeColumnDifference,
    &DatabaseAuxiliaryGroupRowIndex::SumWeightedIntegerColumns4567,
    &DatabaseAuxiliaryGroupRowIndex::ReadColumnSumRate,
    &DatabaseAuxiliaryGroupRowIndex::ReadCombinedColumnRate,
    &DatabaseAuxiliaryGroupRowIndex::ReadWeightedColumnRate,
    &DatabaseAuxiliaryGroupRowIndex::SumCombinedAndWeightedColumnRates,
};

// Reads a floating column using its registered row accessor.
float DatabaseAuxiliaryGroupRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gSplitPitchRates[field])(row);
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

// Transfers the backing rows after the common index fields.
void DatabaseAuxiliaryGroupRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// The columns of a player, and the ones with text.
const char* gPlayerColumns[55] = {
    "playerattrib_audioid", "playerattrib_birthday", "playerattrib_height", "playerattrib_weight",
    "playerattrib_jerseynum", "playerattrib_primary_position", "playerattrib_secondary_position",
    "playerattrib_photo", "playerattrib_bats", "playerattrib_throws", "playerattrib_ditty",
    "playerattrib_hidden", "playerattrib_bunting", "playerattrib_speed", "playerattrib_throwstrength",
    "playerattrib_throwaccuracy", "playerattrib_fielding", "playerattrib_range", "playerattrib_durability",
    "playerattrib_platediscipline", "playerattrib_stealing_aggressive", "playerattrib_baserunning",
    "playerattrib_starpower", "playerattrib_topprospect", "playerattrib_salary",
    "playerattrib_contract_length", "playerattrib_offercount", "playerattrib_personality",
    "playerattrib_playedtoday", "playerattrib_energylevel", "playerattrib_injurytype",
    "playerattrib_injuryduration", "playerattrib_swingtype", "playerattrib_battingstance",
    "playerattrib_catchermask", "playerattrib_hairstyle", "playerattrib_skin_tone",
    "playerattrib_haircolour", "playerattrib_fieldglovecolour", "playerattrib_batcolour",
    "playerattrib_facialhair", "playerattrib_elbowguard", "playerattrib_shinguard",
    "playerattrib_wristband", "playerattrib_face", "playerattrib_face2004style", "playerattrib_bodytype",
    "playerattrib_socks", "playerattrib_batglove", "playerattrib_boneprofile", "playerattrib_promisedrole",
    "playerattrib_tooinjured", "playerattrib_contractvalueadj", "playerattrib_contractyearadj",
    "playerattrib_contractroleadj",
};
const char* gPlayerTextColumns[2] = {
    "first_name", "last_name",
};

// The columns of a batter's ratings against left-handed or right-handed pitchers.
const char* gSplitAttribColumns[27] = {
    "lrattrib_contact", "lrattrib_power", "lrattrib_hit_ul", "lrattrib_hit_cl", "lrattrib_hit_ll",
    "lrattrib_hit_um", "lrattrib_hit_cm", "lrattrib_hit_lm", "lrattrib_hit_ur", "lrattrib_hit_cr",
    "lrattrib_hit_lr", "lrattrib_chasefb", "lrattrib_chaseslowbreak", "lrattrib_chasehardbreak",
    "lrattrib_takefb", "lrattrib_takeslowbreak", "lrattrib_takehardbreak", "lrattrib_missfb",
    "lrattrib_missslowbreak", "lrattrib_misshardbreak", "lrattrib_lf_pct", "lrattrib_cf_pct",
    "lrattrib_rf_pct", "lrattrib_hr_pct", "lrattrib_fb_pct", "lrattrib_ld_pct", "lrattrib_gb_pct",
};

// Allocates and clears the backing rows and initializes the scoped fallback key.
DatabaseExtendedMainRowIndex::DatabaseExtendedMainRowIndex(const char* sourceName, cHashTable* lookup,
                                                         unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// The columns that are worked out from the others.
static float (DatabaseExtendedMainRowIndex::*const gPlayerRates[6])(unsigned int) = {
    &DatabaseExtendedMainRowIndex::ReadField2WithOffset,
    &DatabaseExtendedMainRowIndex::ReadField3WithOffset,
    &DatabaseExtendedMainRowIndex::ReadBirthMonth,
    &DatabaseExtendedMainRowIndex::ReadBirthYear,
    &DatabaseExtendedMainRowIndex::ReadBirthDay,
    &DatabaseExtendedMainRowIndex::ReadSalary,
};

// Uses the registered extended-row reader for the selected floating column.
float DatabaseExtendedMainRowIndex::ReadFloat(int field, unsigned int row)
{
    float value = (this->*gPlayerRates[field])(row);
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

// Field must be 0 or 1. Leave room for the selected field's terminator.
void DatabaseExtendedMainRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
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

// Transfers the backing rows after the common index fields.
void DatabaseExtendedMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the qualified namespace.
DatabaseExtendedSideRowIndex::DatabaseExtendedSideRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashScopedTableKey("Default", "Default");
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

// Returns the empty default text in the caller’s output buffer.
char* DatabaseExtendedSideRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, gEmptyText);
}

// This row format supplies the default for floating-point columns.
float DatabaseExtendedSideRowIndex::ReadFloat(int, unsigned int)
{
    const float value = 0.0f;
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

// The extended side index supplies a no-op text write hook.
void DatabaseExtendedSideRowIndex::WriteText(int, unsigned int, const char*, int)
{
}

// Transfers the backing rows after the common index fields.
void DatabaseExtendedSideRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// The columns of the records that players are close to.
const char* gMilestoneColumns[4] = {
    "playermilestones_firstname", "playermilestones_lastname", "playermilestones_value",
    "playermilestones_mlb",
};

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

// Transfers the fixed block of 30 backing rows after the common index fields.
void DatabaseRow28Index::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, 30 * sizeof(*mRows));
}
