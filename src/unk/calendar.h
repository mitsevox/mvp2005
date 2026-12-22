#ifndef UNK_CALENDAR_H
#define UNK_CALENDAR_H

// The native conversions store and read the hour and minute as separate bytes.
struct HoursAndMinutes {
    unsigned char hours;
    unsigned char minutes;
};

// The native date conversion packs a month byte, day byte and year halfword.
struct PackedCalendarDate {
    unsigned char month;
    unsigned char day;
    unsigned short year;

    PackedCalendarDate() {}
    PackedCalendarDate(int dayOfMonth, int monthOfYear, int calendarYear)
        : month(monthOfYear), day(dayOfMonth), year(calendarYear)
    {
    }
    // The first day of no month, for one that is set after it.
    void Reset()
    {
        month = 0;
        year = 0;
        day = 1;
    }

    // No day at all.
    void Clear()
    {
        month = 0;
        day = 0;
        year = 0;
    }
};

extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time);
extern "C" PackedCalendarDate fn_80329FA0(int ordinalDay);
// The number of the day in the season; the reverse of fn_80329FA0.
extern "C" int fn_80329E74(PackedCalendarDate date);
// The months count from 0 for January, the weekdays from 0 for Sunday.
extern "C" int GregorianWeekday(int month, int day, unsigned short year);
extern "C" int fn_8032A2CC(int month, unsigned short year); // the days in a month

#endif
