// staff.h: the people an organization employs beside its players: managers, coaches, scouts and a
// trainer. The path is ours; the jobs have the names of the organization's columns.
#ifndef COMMON_DATABASE_STAFF_H
#define COMMON_DATABASE_STAFF_H

#include "common/database/picklist.h"

// The five tables that the staff is kept in, one for each kind of job.
enum eStaffTable {
    STAFF_TABLE_MANAGERS,
    STAFF_TABLE_HITTING_COACHES,
    STAFF_TABLE_PITCHING_COACHES,
    STAFF_TABLE_SCOUTS,
    STAFF_TABLE_TRAINERS,
    NUM_STAFF_TABLES
};

// The next table; stops after the last one.
inline eStaffTable& operator++(eStaffTable& table)
{
    table = table <= STAFF_TABLE_TRAINERS ? (eStaffTable)(table + 1) : table;
    return table;
}

// The jobs of an organization: with the major league club, with the clubs of the minors, and for
// the scouts among the amateurs too.
enum eStaffPosition {
    STAFF_MLB_MANAGER,
    STAFF_MINORS_MANAGER,
    STAFF_MLB_HITTINGCOACH,
    STAFF_MINORS_HITTINGCOACH,
    STAFF_MLB_PITCHINGCOACH,
    STAFF_MINORS_PITCHINGCOACH,
    STAFF_MLB_SCOUT,
    STAFF_MINORS_SCOUT,
    STAFF_AMATEUR_SCOUT,
    STAFF_TRAINER,
    STAFF_POSITION_COUNT
};

// The next job; stops at STAFF_POSITION_COUNT.
inline eStaffPosition& operator++(eStaffPosition& position)
{
    position = position < STAFF_POSITION_COUNT ? (eStaffPosition)(position + 1) : position;
    return position;
}

// What a member of the staff is offered for a job.
struct cStaffOffer {
    float mSalary;
    unsigned int mYears;
};

// The jobs for a kind of staff: how many there are, and which one comes at a place among them
// (STAFF_POSITION_COUNT past the last).
int CountStaffPositions(int kind);
eStaffPosition GetStaffPosition(int kind, int place);
eStaffTable GetStaffKind(int position);
// The rows at the start of a kind's table that are nobody to hire.
int GetFirstStaffRow(int kind);

// The names of a kind and of a job, as text IDs.
int GetStaffKindText(int kind);
int GetStaffPositionText(int position);

// The organization's column (eOrgAttrib) that holds who has a job, and the other way round.
int GetStaffField(int position);
eStaffPosition GetFieldStaffPosition(int field);

// How well somebody does a task, from 0 for the best to 4, by a rating and a roll from 0 to 1.
int RollSkill(int skill, float roll);

// A person's row in the table of their kind: whether the disc has them as standard staff, what
// they earn (as money, then in the steps it is kept in) and how many years of the contract are left.
bool IsStandardStaff(int kind, unsigned int staff);
float GetStaffSalary(int kind, unsigned int staff);
int GetStaffSalarySteps(int kind, unsigned int staff);
int GetStaffContractYears(int kind, unsigned int staff);
void SetStaffSalarySteps(int kind, unsigned int staff, int steps);
void SetStaffContractYears(int kind, unsigned int staff, int years);

// Lists of people of one kind: everybody, the ones without a job, and the ones who were made up for a
// dynasty.
void ListStaff(cPickList<int>* staff, int table);
void ListFreeStaff(cPickList<int>* staff, int table);
void ListDynastyStaff(cPickList<int>* staff, int table);
void ListAllStaff(cPickList<int>* staff); // only the trainers, by mistake
void SortStaffByRating(cPickList<int>* staff, int table, int descending);

enum { kNumScoutRatings = 5 };

int GetNumScoutRatings();
int GetScoutRatingField(int index);
// The same for the hitting coaches, the pitching coaches and the trainers.
int GetHittingCoachRatingCount();
int GetHittingCoachRatingColumn(int index);
int GetPitchingCoachRatingCount();
int GetPitchingCoachRatingColumn(int index);
int GetTrainerRatingCount();
int GetTrainerRatingColumn(int index);

// The same for the ratings of a manager.
int GetManagerRatingCount();
int GetManagerRatingColumn(int index);

#endif
