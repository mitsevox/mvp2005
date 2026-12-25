// databaselookuprows.cpp: the tables of the organizations and the teams. The path and the names are ours
// (evidence.tsv).
#include "common/database/databasedescriptorops.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasepacking.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/gamelib.h"

// The columns of a team, and the ones with text.
const char* gTeamColumns[56] = {
    "team_league", "team_division", "team_artid", "team_homeintensity", "team_hidden", "team_climatezone",
    "team_windtype", "team_winddirection", "team_pinchhitter", "team_pinchrunner", "team_pitchersub",
    "team_defensivesub", "team_defensivealign", "team_takepitch", "team_sacbunt", "team_buntforhit",
    "team_pickoff", "team_int_walks", "team_hitandrun", "team_steals", "team_advancebases",
    "team_suicidesqueeze", "team_vs_ana", "team_vs_oak", "team_vs_sea", "team_vs_tex", "team_vs_cws",
    "team_vs_cle", "team_vs_det", "team_vs_kc", "team_vs_min", "team_vs_bal", "team_vs_bos", "team_vs_nyy",
    "team_vs_tam", "team_vs_tor", "team_vs_ari", "team_vs_col", "team_vs_la", "team_vs_sdp", "team_vs_sfg",
    "team_vs_cub", "team_vs_cin", "team_vs_hou", "team_vs_mil", "team_vs_pit", "team_vs_stl",
    "team_vs_atl", "team_vs_fla", "team_vs_mon", "team_vs_nym", "team_vs_phi", "team_vs_al", "team_vs_nl",
    "team_tier_payroll", "team_tier_winpct",
};
const char* gTeamTextColumns[4] = {
    "unique_team", "team_long_name", "team_short_name", "team_location",
};

// The columns of what a club won and lost in each half of the season.
const char* gTeamHalfColumns[4] = {
    "team_wins_1sthalf", "team_losses_1sthalf", "team_wins_2ndhalf", "team_losses_2ndhalf",
};

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupMainRowIndex::DatabaseLookupMainRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey("Default");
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

// The columns that are worked out from the ratings of the club's players.
static float (DatabaseLookupMainRowIndex::*const gTeamRates[5])(unsigned int) = {
    &DatabaseLookupMainRowIndex::ReadHittingAverage,
    &DatabaseLookupMainRowIndex::ReadFieldingAverage,
    &DatabaseLookupMainRowIndex::ReadFieldingAverageAgain,
    &DatabaseLookupMainRowIndex::ReadBaserunningAverage,
    &DatabaseLookupMainRowIndex::ReadOverallAverage,
};

// Dispatches the row to the float reader for this field.
float DatabaseLookupMainRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*gTeamRates[field])(row);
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

// The room for each of the four texts, with the zero at the end.
static const int gTeamTextSizes[4] = {
    4, 20, 4, 14,
};

// Stores one of the four strings, cut to the room for it. A string of exactly that length is not cut, and
// its zero lands on the first byte after the room.
void DatabaseLookupMainRowIndex::WriteText(int field, unsigned int row, const char* text, int length)
{
    if (row >= GetRowCapacity())
        return;
    if (length <= 0)
        length = strlen(text);
    if (length > gTeamTextSizes[field])
        length = gTeamTextSizes[field] - 1;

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

// Transfers the backing rows after the common index fields.
void DatabaseLookupMainRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupByteRowIndex::DatabaseLookupByteRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey("Default");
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

// Returns empty default text in the caller's output buffer.
char* DatabaseLookupByteRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, gEmptyText);
}

// The columns that are worked out from the others.
static float (DatabaseLookupByteRowIndex::*const gTeamHalfRates[8])(unsigned int) = {
    &DatabaseLookupByteRowIndex::SumIntegerColumns02,
    &DatabaseLookupByteRowIndex::SumIntegerColumns13,
    &DatabaseLookupByteRowIndex::SumFloatColumns34,
    &DatabaseLookupByteRowIndex::SumIntegerColumns01,
    &DatabaseLookupByteRowIndex::SumIntegerColumns23,
    &DatabaseLookupByteRowIndex::ReadFloatColumn0Share,
    &DatabaseLookupByteRowIndex::ReadIntegerColumn0Share,
    &DatabaseLookupByteRowIndex::ReadIntegerColumn2Share,
};

// Evaluates a floating-point column for the selected row.
float DatabaseLookupByteRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*gTeamHalfRates[field])(row);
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

// Leaves the row intact because this index has no text field to write.
void DatabaseLookupByteRowIndex::WriteText(int, unsigned int, const char*, int)
{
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

// Transfers the backing rows after the common index fields.
void DatabaseLookupByteRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}

// Allocates the row storage and sets the fallback key in the unqualified namespace.
DatabaseLookupTailRowIndex::DatabaseLookupTailRowIndex(const char* sourceName, cHashTable* lookup, unsigned int rowCount)
    : cDatabaseIndex(sourceName, lookup, rowCount),
      mRows(0)
{
    mRows = new ((cMemHeap*)0) Row[GetRowCapacity()];
    MEM_clear(mRows, GetRowCapacity() * sizeof(*mRows));
    mFallbackKey = HashTableKey("Default");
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

// Supplies the default empty text for an index with numeric columns only.
char* DatabaseLookupTailRowIndex::ReadText(int, unsigned int, char* output)
{
    return strcpy(output, gEmptyText);
}

// The column that is worked out from the others.
static float (DatabaseLookupTailRowIndex::*const gLookupTailRates[1])(unsigned int) = {
    &DatabaseLookupTailRowIndex::ReadIntegerColumn0Share,
};

// Reads a floating column using its registered row accessor.
float DatabaseLookupTailRowIndex::ReadFloat(int field, unsigned int row)
{
    return (this->*gLookupTailRates[field])(row);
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

// Returns column 0 as a fraction of both columns, with zero for a nonpositive total.
float DatabaseLookupTailRowIndex::ReadIntegerColumn0Share(unsigned int row)
{
    float first = ReadInt(0, row);
    float second = ReadInt(1, row);
    float total = first + second;
    float share = total > 0.0f ? first / total : 0.0f;
    return share;
}

// Transfers the backing rows after the common index fields.
void DatabaseLookupTailRowIndex::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    cDatabaseIndex::Transfer(cursor, transfer);
    transfer.TransferBytes(cursor, mRows, GetRowCapacity() * sizeof(*mRows));
}
