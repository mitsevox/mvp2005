// fieldpoints.h: the bases and the mound on the field, and the fixed dates of the season. Every gameplay
// object holds its own copy. All names are ours.
#ifndef FIELDPOINTS_H
#define FIELDPOINTS_H

#include "common/ai/general/basedirections.h"

// A calendar date in the packed form of src/unk/calendar.h, set as the game starts.
struct SeasonDate {
    unsigned char mMonth;    // 0x00 1 for January
    unsigned char mDay;      // 0x01
    unsigned short mYear;    // 0x02

    SeasonDate(int day, int month, int year) : mMonth(month), mDay(day), mYear(year) {}
};

// Five dates in 2005. The fourth, July 31, is the real season's trade deadline. What the game uses
// them for is not known here.
static const SeasonDate kSeasonDate0(1, 3, 2005);
static const SeasonDate kSeasonDate1(29, 3, 2005);
static const SeasonDate kSeasonDate2(15, 5, 2005);
static const SeasonDate kSeasonDate3(31, 7, 2005);
static const SeasonDate kSeasonDate4(1, 11, 2005);

#endif
