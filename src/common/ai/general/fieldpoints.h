// fieldpoints.h: the bases and the mound on the field, and the fixed dates of the season. Every gameplay
// object holds its own copy. All names are ours.
#ifndef FIELDPOINTS_H
#define FIELDPOINTS_H

#include "common/ai/general/basedirections.h"
#include "common/calendar.h"

// The square of a distance that is given in feet, to compare with a squared distance in inches.
#define FEET_SQUARED(feet) (((feet) * 12.0f) * ((feet) * 12.0f))

// A day of 2005, the year in which a franchise starts.
inline PackedCalendarDate GetFirstSeasonDate(int day, int month)
{
    return PackedCalendarDate(day, month, 2005);
}

// Dates in 2005. Outside franchise mode a trade counts the ages of the players on the second, March 29.
// The starting pitchers of the all-star game are known from the first Sunday on or after the third, May 15.
// Trades end on the fourth, July 31, which is also the date of a new game.
static const PackedCalendarDate kSeasonDate0 = GetFirstSeasonDate(1, 3);
static const PackedCalendarDate kSeasonDate1 = GetFirstSeasonDate(29, 3);
static const PackedCalendarDate kSeasonDate2 = GetFirstSeasonDate(15, 5);
static const PackedCalendarDate kTradeDeadline = GetFirstSeasonDate(31, 7);
static const PackedCalendarDate kSeasonDate4 = GetFirstSeasonDate(1, 11);

#endif
