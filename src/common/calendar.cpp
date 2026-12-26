// calendar.cpp: dates, days and times. The game counts days from January 1, 1948 and times of day in
// minutes. Included by debug_all.cpp. The file name is ours.
#include "common/calendar.h"

// The first day that the game can count.
PackedCalendarDate gFirstDay(1, 1, 1948);

// The days in each month of a year that is not a leap year.
static const unsigned char kDaysInMonths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// Counts the days up to a date, with January 1, 1948 as day 1. A year below 100 is one of the 1900s.
extern "C" int GetDayNumber(PackedCalendarDate date)
{
    if (date.year <= 99)
        date.year += 1900;
    int days = 0;
    --date.month;
    for (int month = 0; month < date.month; ++month)
        days += GetDaysInMonth(month % 12, date.year);
    days += date.day;
    int year = gFirstDay.year;
    int done = 0;
    while (!done) {
        if (year + 4 > date.year) {
            while (!done) {
                if (year + 1 > date.year) {
                    done = 1;
                } else {
                    int daysInYear = IsGregorianLeapYear(year) == 1 ? 366 : 365;
                    days += daysInYear;
                    ++year;
                }
            }
        } else {
            int daysInYears = IsGregorianLeapYear(year) == 1 ? 1461 : 1460;
            days += daysInYears;
            year += 4;
        }
    }
    return days;
}

// The date of a day counted from January 1, 1948, which is day 1.
extern "C" PackedCalendarDate GetDayDate(int day)
{
    if (day <= 0)
        return gFirstDay;
    int year = gFirstDay.year;
    int done = 0;
    while (!done) {
        int days = IsGregorianLeapYear(year) == 1 ? 1461 : 1460;
        if (day <= days) {
            while (!done) {
                days = IsGregorianLeapYear(year) == 1 ? 366 : 365;
                if (day <= days) {
                    done = 1;
                } else {
                    day -= days;
                    ++year;
                }
            }
        } else {
            day -= days;
            year += 4;
        }
    }
    int month = 0;
    int days;
    while (day > (days = GetDaysInMonth(month, year))) {
        day -= days;
        int next = (month + 1) % 12;
        month = next;
    }
    PackedCalendarDate date(day, month + 1, year);
    return date;
}

// The hour and the minute of a time counted in minutes from midnight.
extern "C" HoursAndMinutes MinutesToHoursAndMinutes(int minutes)
{
    HoursAndMinutes time;
    time.hours = minutes / 60;
    time.minutes = minutes - time.hours * 60;
    return time;
}

// Converts the record's hour and minute components to a count in minutes.
extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time)
{
    return time.hours * 60 + time.minutes;
}

// Returns the Gregorian weekday with Sunday at zero. The input month is zero-based.
extern "C" int GregorianWeekday(int month, int day, unsigned short year)
{
    int monthNumber = month + 1;
    int adjustment = (14 - monthNumber) / 12;
    int adjustedYear = year - adjustment;
    int adjustedMonth = monthNumber + 12 * adjustment - 2;
    return (day + adjustedYear + adjustedYear / 4 - adjustedYear / 100 + adjustedYear / 400 +
            31 * adjustedMonth / 12) % 7;
}

// When a game of each part of the day starts: 1:05, 6:05 or 7:05 in the afternoon.
extern "C" int GetGameStartTime(int timeOfDay)
{
    HoursAndMinutes time;
    time.hours = 13;
    time.minutes = 5;
    switch (timeOfDay) {
    case TIME_DAY:
        time.hours = 13;
        time.minutes = 5;
        break;
    case TIME_EVENING:
        time.hours = 18;
        time.minutes = 5;
        break;
    case TIME_NIGHT:
        time.hours = 19;
        time.minutes = 5;
        break;
    }
    return HoursAndMinutesToMinutes(time);
}

// The part of the day that a time is in: evening is from five to seven.
extern "C" int GetTimeOfDay(int minutes)
{
    HoursAndMinutes time = MinutesToHoursAndMinutes(minutes);
    if (time.hours > 16) {
        if (time.hours >= 17 && time.hours <= 18)
            return TIME_EVENING;
        return TIME_NIGHT;
    }
    return TIME_DAY;
}

// How many days a month has. January is month 0.
extern "C" unsigned int GetDaysInMonth(int month, unsigned short year)
{
    if (month == 1) {
        unsigned char days = kDaysInMonths[month] + (IsGregorianLeapYear(year) == 1);
        return days;
    }
    return kDaysInMonths[month];
}

// Applies the Gregorian century and four-century exceptions.
extern "C" int IsGregorianLeapYear(unsigned short year)
{
    if (year % 4 == 0) {
        if (year % 100 == 0)
            return year % 400 == 0;
        return 1;
    }
    return 0;
}

// The weekday of a date, with Sunday at zero.
static inline int GetDateWeekday(PackedCalendarDate date)
{
    return GregorianWeekday(date.month - 1, date.day, date.year);
}

// Finds the first requested weekday on or after the starting day, within seven days.
extern "C" int FindNextGregorianWeekday(int ordinalDay, int weekday)
{
    for (int offset = 0; offset <= 6; ++offset) {
        int day = ordinalDay + offset;
        if (GetDateWeekday(GetDayDate(day)) == weekday)
            return day;
    }
    return ordinalDay;
}
