#ifndef CALENDAR_H
#define CALENDAR_H

// The native conversions store and read the hour and minute as separate bytes.
struct HoursAndMinutes {
    unsigned char hours;
    unsigned char minutes;

    HoursAndMinutes() : hours(0), minutes(0) {}
    HoursAndMinutes(unsigned char hours, unsigned char minutes) : hours(hours), minutes(minutes) {}
};

// The native date conversion packs a month byte, day byte and year halfword.
struct PackedCalendarDate {
    unsigned char month;
    unsigned char day;
    unsigned short year;

    PackedCalendarDate() : month(0), day(0), year(0) {}
    PackedCalendarDate(unsigned char dayOfMonth, unsigned char month, unsigned short year)
        : month(month), day(dayOfMonth), year(year)
    {
    }
};

// A date from its three parts.
inline PackedCalendarDate MakeDate(int day, int month, unsigned short year)
{
    return PackedCalendarDate(day, month, year);
}

// The three parts of the day that a game can start in.
enum { TIME_DAY, TIME_EVENING, TIME_NIGHT, NUM_TIMES };

// A time of day, in minutes from midnight and in hours and minutes.
extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time);
extern "C" HoursAndMinutes MinutesToHoursAndMinutes(int minutes);
// The part of the day that a time is in, and when a game starts in each part.
extern "C" int GetTimeOfDay(int minutes);
extern "C" int GetGameStartTime(int timeOfDay);

// Days are counted from January 1, 1948, which is day 1.
extern "C" PackedCalendarDate GetDayDate(int day);
extern "C" int GetDayNumber(PackedCalendarDate date);
// January is month 0 and Sunday is day 0 of the week.
extern "C" unsigned int GetDaysInMonth(int month, unsigned short year);
extern "C" int IsGregorianLeapYear(unsigned short year);
extern "C" int GregorianWeekday(int month, int day, unsigned short year);
extern "C" int FindNextGregorianWeekday(int ordinalDay, int weekday);

// How old someone born on a day is: on another day, or before the season of 2005 starts.
extern "C" int GetAgeOnDay(int birthDay, int day);
extern "C" int GetAgeBeforeSeason(int birthDay);

#endif
