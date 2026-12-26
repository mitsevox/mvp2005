// datalookup.h: finds a column of the database by its name. EA's datalookup.cpp stood in this folder, so the
// path is EA's as far as the folder. The class and its header are ours.
#ifndef COMMON_DATABASE_COMPONENTS_DATALOOKUP_H
#define COMMON_DATABASE_COMPONENTS_DATALOOKUP_H

#include "gamelib/corelib/hashtable.h"

// What a column can hold.
enum eColumnType {
    COLUMN_INT = 0,
    COLUMN_TEXT = 3
};

// The columns of the database's tables, which are the headings of the text files too.
extern const char* gPlayerColumns[];
extern const char* gPlayerTextColumns[];
extern const char* gSplitAttribColumns[];
extern const char* gPitchAttribColumns[];
extern const char* gTeamColumns[];
extern const char* gTeamTextColumns[];
extern const char* gTeamHalfColumns[];
extern const char* gBatStatColumns[];
extern const char* gSplitBatStatColumns[];
extern const char* gPitchStatColumns[];
extern const char* gSplitPitchStatColumns[];
extern const char* gFieldStatColumns[];
extern const char* kOrganizationFieldNames[];
extern const char* gBatCareerColumns[];
extern const char* gPitchCareerColumns[];
extern const char* gManagerColumns[];

// How many columns each table has.
enum {
    NUM_PLAYER_COLUMNS = 55,
    NUM_PLAYER_TEXT_COLUMNS = 2,
    NUM_SPLIT_ATTRIB_COLUMNS = 27,
    NUM_PITCH_ATTRIB_COLUMNS = 28,
    NUM_TEAM_COLUMNS = 56,
    NUM_TEAM_TEXT_COLUMNS = 4,
    NUM_TEAM_HALF_COLUMNS = 4,
    NUM_BAT_STAT_COLUMNS = 4,
    NUM_SPLIT_BAT_STAT_COLUMNS = 12,
    NUM_PITCH_STAT_COLUMNS = 14,
    NUM_SPLIT_PITCH_STAT_COLUMNS = 11,
    NUM_FIELD_STAT_COLUMNS = 3,
    NUM_ORGANIZATION_COLUMNS = 35,
    NUM_BAT_CAREER_COLUMNS = 7,
    NUM_PITCH_CAREER_COLUMNS = 9,
    NUM_MANAGER_COLUMNS = 22
};

// The type and the number of a column by its name, for all tables at once.
class cDataLookup {
public:
    cDataLookup();

    // The type of a column, or -1 for a name that no table has.
    int GetType(const char* name, int length)
    {
        int type, column;
        return mColumns.FindValues(type, column, name, length) ? type : -1;
    }
    // The number of a column in its table, or -1.
    int GetColumn(const char* name, int length)
    {
        int type, column;
        return mColumns.FindValues(type, column, name, length) ? column : -1;
    }

private:
    cHashTable mColumns;
};

#endif
