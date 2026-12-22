// fieldpoints.h: the bases and the mound on the field, and the fixed dates of the season. Every gameplay
// object holds its own copy. All names are ours.
#ifndef FIELDPOINTS_H
#define FIELDPOINTS_H

#include "common/ai/general/basedirections.h"
#include "unk/calendar.h"

// Dates in 2005. Trades end on the fourth, July 31, which is also the date of a new game. No code reads
// the others.
static const PackedCalendarDate kSeasonDate0(1, 3, 2005);
static const PackedCalendarDate kSeasonDate1(29, 3, 2005);
static const PackedCalendarDate kSeasonDate2(15, 5, 2005);
static const PackedCalendarDate kTradeDeadline(31, 7, 2005);
static const PackedCalendarDate kSeasonDate4(1, 11, 2005);

#endif
