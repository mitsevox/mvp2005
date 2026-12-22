#ifndef COMMON_DATABASE_PLAYERSORT_H
#define COMMON_DATABASE_PLAYERSORT_H

#include "common/database/databasetablemanager.h"
#include "common/database/picklist.h"

// Whether two values are in the wrong order. IsLess puts the highest first, IsGreater the lowest.
typedef int (*ValueComparison)(float first, float second);

inline int IsLess(float first, float second)
{
    return first < second;
}

inline int IsGreater(float first, float second)
{
    return first > second;
}

// Each of these orders a list of players by one statistic. Equal players keep their places, so a
// second sort decides first and the one before it breaks its ties.
inline void SortByPitchingAverage(cPickList<int>& players, int field, int level, int isDescending)
{
    unsigned int count = players.GetCount();
    if (count == 0)
        return;
    float first = 0.0f;
    float second = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int player = players[j];
            int next = players[j + 1];
            first = fn_800748D4(manager, field, player, level);
            second = fn_800748D4(manager, field, next, level);
            if (compare(first, second)) {
                players.Set(j, next);
                players.Set(j + 1, player);
            }
        }
    }
}

inline void SortByPitchingSplit(cPickList<int>& players, int field, int level, int split,
                                int isDescending)
{
    unsigned int count = players.GetCount();
    if (count == 0)
        return;
    float first = 0.0f;
    float second = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int player = players[j];
            int next = players[j + 1];
            first = fn_80075094(manager, field, player, level, split);
            second = fn_80075094(manager, field, next, level, split);
            if (compare(first, second)) {
                players.Set(j, next);
                players.Set(j + 1, player);
            }
        }
    }
}

inline void SortByBattingAverage(cPickList<int>& players, int field, int level, int split,
                                 int isDescending)
{
    unsigned int count = players.GetCount();
    if (count == 0)
        return;
    float first = 0.0f;
    float second = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int player = players[j];
            int next = players[j + 1];
            first = fn_80073C10(manager, field, player, level, split);
            second = fn_80073C10(manager, field, next, level, split);
            if (compare(first, second)) {
                players.Set(j, next);
                players.Set(j + 1, player);
            }
        }
    }
}

inline void SortByBattingSplit(cPickList<int>& players, int field, int level, int split,
                               int isDescending)
{
    unsigned int count = players.GetCount();
    if (count == 0)
        return;
    float first = 0.0f;
    float second = 0.0f;
    ValueComparison compare = isDescending ? IsLess : IsGreater;
    cDatabaseTableManager* manager = lbl_8061930C;
    for (unsigned int i = 0; i < count; ++i) {
        for (unsigned int j = 0; j < count - i - 1; ++j) {
            int player = players[j];
            int next = players[j + 1];
            first = fn_800739E0(manager, field, player, level, split);
            second = fn_800739E0(manager, field, next, level, split);
            if (compare(first, second)) {
                players.Set(j, next);
                players.Set(j + 1, player);
            }
        }
    }
}

#endif
