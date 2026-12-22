// fieldpoints.h: the bases and the mound on the field, the directions between them, and the fixed
// dates of the season. Every gameplay object holds its own copy and works the directions out as the
// game starts. All names are ours.
#ifndef FIELDPOINTS_H
#define FIELDPOINTS_H

#include "realcore/realmath.h"
#include "unk/calendar.h"

// The square of a distance that is given in feet, to compare with a squared distance in inches.
#define FEET_SQUARED(feet) (((feet) * 12.0f) * ((feet) * 12.0f))

// First, second and third base, then home plate.
static const COORD3 kBasePositions[4] = {
    { 7.5f, 0.0f, 1072.5f },
    { 1080.0f, 0.0f, 1080.0f },
    { 1072.5f, 0.0f, 7.5f },
    { 7.5f, 0.0f, 7.5f },
};

// The pitcher's spot on the mound.
static const COORD3 kMoundPosition = { 513.3595f, 0.0f, 513.3595f };

// The unit direction from one of these points to another.
static const COORD3 kHomeToMound = Normalize(Subtract(kMoundPosition, kBasePositions[3]));
static const COORD3 kMoundToHome = Normalize(Subtract(kBasePositions[3], kMoundPosition));
static const COORD3 kSecondToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[1]));
static const COORD3 kThirdToSecond = Normalize(Subtract(kBasePositions[1], kBasePositions[2]));
static const COORD3 kFirstToSecond = Normalize(Subtract(kBasePositions[1], kBasePositions[0]));
static const COORD3 kSecondToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[1]));
static const COORD3 kHomeToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[3]));
static const COORD3 kThirdToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[2]));
static const COORD3 kSecondToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[1]));
static const COORD3 kHomeToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[3]));
static const COORD3 kFirstToHome = Normalize(Subtract(kBasePositions[3], kBasePositions[0]));
static const COORD3 kFirstToThird = Normalize(Subtract(kBasePositions[2], kBasePositions[0]));
static const COORD3 kThirdToFirst = Normalize(Subtract(kBasePositions[0], kBasePositions[2]));

// Dates in 2005. Trades end on the fourth, July 31, which is also the date of a new game. No code reads
// the others.
static const PackedCalendarDate kSeasonDate0(1, 3, 2005);
static const PackedCalendarDate kSeasonDate1(29, 3, 2005);
static const PackedCalendarDate kSeasonDate2(15, 5, 2005);
static const PackedCalendarDate kTradeDeadline(31, 7, 2005);
static const PackedCalendarDate kSeasonDate4(1, 11, 2005);

#endif
