// staff.h: the managers, coaches, scouts and trainers of the organizations. The file name and the
// names here are ours.
#ifndef STAFF_H
#define STAFF_H

#include "common/database/picklist.h"

// The jobs of a franchise's staff.
enum eStaffPosition {
    STAFF_MANAGER,
    STAFF_MANAGER_2,
    STAFF_HITTING_COACH,
    STAFF_HITTING_COACH_2,
    STAFF_PITCHING_COACH,
    STAFF_PITCHING_COACH_2,
    STAFF_SCOUT,
    STAFF_SCOUT_2,
    STAFF_SCOUT_3,
    STAFF_TRAINER,
    STAFF_POSITION_COUNT
};

// The next job; stops at STAFF_POSITION_COUNT.
inline eStaffPosition& operator++(eStaffPosition& position)
{
    position = position < STAFF_POSITION_COUNT ? (eStaffPosition)(position + 1) : position;
    return position;
}

// The five tables that the staff is kept in, one for each kind of job.
enum eStaffTable {
    STAFF_TABLE_MANAGERS,
    STAFF_TABLE_HITTING_COACHES,
    STAFF_TABLE_PITCHING_COACHES,
    STAFF_TABLE_SCOUTS,
    STAFF_TABLE_TRAINERS
};

// The next table; stops after the last one.
inline eStaffTable& operator++(eStaffTable& table)
{
    table = table <= STAFF_TABLE_TRAINERS ? (eStaffTable)(table + 1) : table;
    return table;
}

// What a member of the staff is offered for a job.
struct cStaffOffer {
    float mSalary;
    int mYears;
};

void ListStaff(cPickList<int>* staff, int table);
void ListFreeStaff(cPickList<int>* staff, int table);
void ListDynastyStaff(cPickList<int>* staff, int table);
void ListAllStaff(cPickList<int>* staff); // only the trainers, by mistake
void SortStaffByRating(cPickList<int>* staff, int table, int descending);

enum { kNumScoutRatings = 5 };

int GetNumScoutRatings();
int GetScoutRatingField(int index);

#endif
