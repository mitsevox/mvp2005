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

    // The first day of no month, for one that is set after it.
    void Reset()
    {
        month = 0;
        year = 0;
        day = 1;
    }
};

// The trade deadline: July 31, 2005.
extern PackedCalendarDate lbl_806877AC;

extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time);
extern "C" PackedCalendarDate fn_80329FA0(int ordinalDay);
// The number of the day in the season; the reverse of fn_80329FA0.
extern "C" int fn_80329E74(PackedCalendarDate date);

#endif
