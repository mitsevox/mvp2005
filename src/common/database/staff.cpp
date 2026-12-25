// staff.cpp: the staff of an organization: which jobs there are and who can do them, and what the
// database keeps about everybody. The path and the names are ours (evidence.tsv).
#include "common/database/staff.h"

#include "common/database/databasetablemanager.h"
#include "common/database/databasecolumns.h"
#include "common/database/namelist.h"
#include "common/deleteandclear.h"
#include "gamelib/gamelib.h"

// For RollSkill: the rating below which each group ends, and the chances of the five outcomes.
enum { NUM_SKILL_GROUPS = 12, NUM_SKILL_OUTCOMES = 5 };

// The kind of staff for each job.
eStaffTable gStaffKinds[STAFF_POSITION_COUNT] = {
    STAFF_TABLE_MANAGERS,         STAFF_TABLE_MANAGERS,         STAFF_TABLE_HITTING_COACHES,
    STAFF_TABLE_HITTING_COACHES,  STAFF_TABLE_PITCHING_COACHES, STAFF_TABLE_PITCHING_COACHES,
    STAFF_TABLE_SCOUTS,           STAFF_TABLE_SCOUTS,           STAFF_TABLE_SCOUTS,
    STAFF_TABLE_TRAINERS,
};

// The names that made-up people get, while they are in memory.
cNameList* gNameList = 0;

// How many jobs there are for a kind of staff.
int CountStaffPositions(int kind)
{
    int count = 0;
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        if (gStaffKinds[position] == kind)
            ++count;
    }
    return count;
}

// The job at a place among those for a kind of staff.
eStaffPosition GetStaffPosition(int kind, int place)
{
    int count = 0;
    eStaffPosition result = STAFF_POSITION_COUNT;
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        if (gStaffKinds[position] == kind) {
            if (count == place) {
                result = position;
                break;
            }
            ++count;
        }
    }
    return result;
}

// The first row of a kind's table that can be hired. The first manager is nobody.
int GetFirstStaffRow(int kind)
{
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        return 1;
    case STAFF_TABLE_HITTING_COACHES:
        return 0;
    case STAFF_TABLE_PITCHING_COACHES:
        return 0;
    case STAFF_TABLE_SCOUTS:
        return 0;
    case STAFF_TABLE_TRAINERS:
        return 0;
    }
    return 0;
}

// The text ID of a kind of staff.
int GetStaffKindText(int kind)
{
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        return 0x5942;
    case STAFF_TABLE_HITTING_COACHES:
        return 0x5944;
    case STAFF_TABLE_PITCHING_COACHES:
        return 0x5943;
    case STAFF_TABLE_SCOUTS:
        return 0x5945;
    case STAFF_TABLE_TRAINERS:
        return 0x5B05;
    }
    return 0;
}

// The kind of staff that a job is for.
eStaffTable GetStaffKind(int position)
{
    switch (position) {
    case STAFF_MLB_MANAGER:
        return STAFF_TABLE_MANAGERS;
    case STAFF_MINORS_MANAGER:
        return STAFF_TABLE_MANAGERS;
    case STAFF_MLB_HITTINGCOACH:
        return STAFF_TABLE_HITTING_COACHES;
    case STAFF_MINORS_HITTINGCOACH:
        return STAFF_TABLE_HITTING_COACHES;
    case STAFF_MLB_PITCHINGCOACH:
        return STAFF_TABLE_PITCHING_COACHES;
    case STAFF_MINORS_PITCHINGCOACH:
        return STAFF_TABLE_PITCHING_COACHES;
    case STAFF_MLB_SCOUT:
        return STAFF_TABLE_SCOUTS;
    case STAFF_MINORS_SCOUT:
        return STAFF_TABLE_SCOUTS;
    case STAFF_AMATEUR_SCOUT:
        return STAFF_TABLE_SCOUTS;
    case STAFF_TRAINER:
        return STAFF_TABLE_TRAINERS;
    }
    return NUM_STAFF_TABLES;
}

// The organization's column that holds who has a job.
int GetStaffField(int position)
{
    switch (position) {
    case STAFF_MLB_MANAGER:
        return ORG_MLB_MANAGER;
    case STAFF_MINORS_MANAGER:
        return ORG_MINORS_MANAGER;
    case STAFF_MLB_HITTINGCOACH:
        return ORG_MLB_HITTINGCOACH_NL;
    case STAFF_MINORS_HITTINGCOACH:
        return ORG_MINORS_HITTINGCOACH_NL;
    case STAFF_MLB_PITCHINGCOACH:
        return ORG_MLB_PITCHINGCOACH_NL;
    case STAFF_MINORS_PITCHINGCOACH:
        return ORG_MINORS_PITCHINGCOACH_NL;
    case STAFF_MLB_SCOUT:
        return ORG_MLB_SCOUT_NL;
    case STAFF_MINORS_SCOUT:
        return ORG_MINORS_SCOUT_NL;
    case STAFF_AMATEUR_SCOUT:
        return ORG_AMATEUR_SCOUT_NL;
    case STAFF_TRAINER:
        return ORG_TRAINER_NL;
    }
    return ORG_MLB_MANAGER;
}

// The job that one of the organization's columns is for.
eStaffPosition GetFieldStaffPosition(int field)
{
    const int fields[STAFF_POSITION_COUNT] = {
        ORG_MLB_MANAGER,
        ORG_MINORS_MANAGER,
        ORG_MLB_HITTINGCOACH_NL,
        ORG_MINORS_HITTINGCOACH_NL,
        ORG_MLB_PITCHINGCOACH_NL,
        ORG_MINORS_PITCHINGCOACH_NL,
        ORG_MLB_SCOUT_NL,
        ORG_MINORS_SCOUT_NL,
        ORG_AMATEUR_SCOUT_NL,
        ORG_TRAINER_NL
    };
    for (eStaffPosition position = STAFF_MLB_MANAGER; position < STAFF_POSITION_COUNT; ++position) {
        if (fields[position] == field)
            return position;
    }
    return STAFF_POSITION_COUNT;
}

// The text ID of a job.
int GetStaffPositionText(int position)
{
    switch (position) {
    case STAFF_MLB_MANAGER:
        return 0x5AA0;
    case STAFF_MINORS_MANAGER:
        return 0x5AA1;
    case STAFF_MLB_HITTINGCOACH:
        return 0x5AA2;
    case STAFF_MINORS_HITTINGCOACH:
        return 0x5AA3;
    case STAFF_MLB_PITCHINGCOACH:
        return 0x5AA4;
    case STAFF_MINORS_PITCHINGCOACH:
        return 0x5AA5;
    case STAFF_MLB_SCOUT:
        return 0x5AA6;
    case STAFF_MINORS_SCOUT:
        return 0x5AA7;
    case STAFF_AMATEUR_SCOUT:
        return 0x5AA8;
    case STAFF_TRAINER:
        return 0x5AA9;
    }
    return 0;
}

// The chances of the five outcomes for each group, and the rating below which each group ends. The row for
// ratings of 70 to 74 adds up to 1.15 and passes 1 with its fourth chance, so the fifth outcome never comes
// up there.
static const float gSkillChances[NUM_SKILL_GROUPS][NUM_SKILL_OUTCOMES] = {
    { 0.2f, 0.25f, 0.1f, 0.25f, 0.2f },
    { 0.15f, 0.25f, 0.2f, 0.25f, 0.15f },
    { 0.1f, 0.25f, 0.3f, 0.25f, 0.1f },
    { 0.1f, 0.2f, 0.4f, 0.2f, 0.1f },
    { 0.05f, 0.2f, 0.5f, 0.2f, 0.05f },
    { 0.05f, 0.15f, 0.6f, 0.15f, 0.05f },
    { 0.05f, 0.1f, 0.7f, 0.25f, 0.05f },
    { 0.025f, 0.1f, 0.75f, 0.1f, 0.025f },
    { 0.025f, 0.075f, 0.8f, 0.075f, 0.025f },
    { 0.0f, 0.075f, 0.85f, 0.075f, 0.0f },
    { 0.0f, 0.05f, 0.9f, 0.05f, 0.0f },
    { 0.0f, 0.025f, 0.95f, 0.025f, 0.0f },
};
static const int gSkillGroups[NUM_SKILL_GROUPS] = {
    30, 40, 50, 60, 65, 70, 75, 80, 85, 90, 95, 100,
};

// Rolls how well somebody does a task. The better the rating, the better the chances.
int RollSkill(int skill, float roll)
{
    int group = 0;
    float chance = 0.0f;
    int i;
    int groupCount = NUM_SKILL_GROUPS;
    for (i = 0; i < groupCount; ++i) {
        if (skill < gSkillGroups[i]) {
            group = i;
            break;
        }
    }
    for (i = 0; i < NUM_SKILL_OUTCOMES; ++i) {
        chance += gSkillChances[group][i];
        if (roll < chance)
            return i;
    }
    return NUM_SKILL_OUTCOMES - 1;
}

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

// Whether somebody is one of the standard staff, whom the staff generator makes up for a dynasty.
bool IsStandardStaff(int kind, unsigned int staff)
{
    cDatabaseTableManager* database = lbl_8061930C;
    bool isStandard = false;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        isStandard = database->ReadTable0IntByKey(MANAGER_STANDARD_NL, staff) != 0;
        break;
    case STAFF_TABLE_HITTING_COACHES:
        isStandard = database->ReadTable1IntByKey(HITTINGCOACH_STANDARD_NL, staff) != 0;
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        isStandard = database->ReadTable2IntByKey(PITCHINGCOACH_STANDARD_NL, staff) != 0;
        break;
    case STAFF_TABLE_SCOUTS:
        isStandard = database->ReadTable3IntByKey(SCOUT_STANDARD_NL, staff) != 0;
        break;
    case STAFF_TABLE_TRAINERS:
        isStandard = database->ReadTable4IntByKey(TRAINER_STANDARD_NL, staff) != 0;
        break;
    }
    return isStandard;
}

// What somebody earns.
float GetStaffSalary(int kind, unsigned int staff)
{
    int steps = GetStaffSalarySteps(kind, staff);
    float salary = lbl_8061930C->GetStaffSalary(steps);
    return salary;
}

// The same in the steps it is kept in.
int GetStaffSalarySteps(int kind, unsigned int staff)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int steps = 0;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        steps = database->ReadTable0IntByKey(MANAGER_SALARY, staff);
        break;
    case STAFF_TABLE_HITTING_COACHES:
        steps = database->ReadTable1IntByKey(HITTINGCOACH_SALARY, staff);
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        steps = database->ReadTable2IntByKey(PITCHINGCOACH_SALARY, staff);
        break;
    case STAFF_TABLE_SCOUTS:
        steps = database->ReadTable3IntByKey(SCOUT_SALARY, staff);
        break;
    case STAFF_TABLE_TRAINERS:
        steps = database->ReadTable4IntByKey(TRAINER_SALARY, staff);
        break;
    }
    return steps;
}

// The years that are left of a contract.
int GetStaffContractYears(int kind, unsigned int staff)
{
    cDatabaseTableManager* database = lbl_8061930C;
    int years = 0;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        years = database->ReadTable0IntByKey(MANAGER_CONTRACTLEN, staff);
        break;
    case STAFF_TABLE_HITTING_COACHES:
        years = database->ReadTable1IntByKey(HITTINGCOACH_CONTRACTLEN, staff);
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        years = database->ReadTable2IntByKey(PITCHINGCOACH_CONTRACTLEN, staff);
        break;
    case STAFF_TABLE_SCOUTS:
        years = database->ReadTable3IntByKey(SCOUT_CONTRACTLEN, staff);
        break;
    case STAFF_TABLE_TRAINERS:
        years = database->ReadTable4IntByKey(TRAINER_CONTRACTLEN, staff);
        break;
    }
    return years;
}

// Sets the salary of somebody, in the steps it is kept in.
void SetStaffSalarySteps(int kind, unsigned int staff, int steps)
{
    cDatabaseTableManager* database = lbl_8061930C;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        database->WriteTable0IntByKey(MANAGER_SALARY, staff, steps);
        break;
    case STAFF_TABLE_HITTING_COACHES:
        database->WriteTable1IntByKey(HITTINGCOACH_SALARY, staff, steps);
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        database->WriteTable2IntByKey(PITCHINGCOACH_SALARY, staff, steps);
        break;
    case STAFF_TABLE_SCOUTS:
        database->WriteTable3IntByKey(SCOUT_SALARY, staff, steps);
        break;
    case STAFF_TABLE_TRAINERS:
        database->WriteTable4IntByKey(TRAINER_SALARY, staff, steps);
        break;
    }
}

// Sets the years that are left of a contract.
void SetStaffContractYears(int kind, unsigned int staff, int years)
{
    cDatabaseTableManager* database = lbl_8061930C;
    switch (kind) {
    case STAFF_TABLE_MANAGERS:
        database->WriteTable0IntByKey(MANAGER_CONTRACTLEN, staff, years);
        break;
    case STAFF_TABLE_HITTING_COACHES:
        database->WriteTable1IntByKey(HITTINGCOACH_CONTRACTLEN, staff, years);
        break;
    case STAFF_TABLE_PITCHING_COACHES:
        database->WriteTable2IntByKey(PITCHINGCOACH_CONTRACTLEN, staff, years);
        break;
    case STAFF_TABLE_SCOUTS:
        database->WriteTable3IntByKey(SCOUT_CONTRACTLEN, staff, years);
        break;
    case STAFF_TABLE_TRAINERS:
        database->WriteTable4IntByKey(TRAINER_CONTRACTLEN, staff, years);
        break;
    }
}
