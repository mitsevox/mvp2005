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
};

// The trade deadline: July 31, 2005.
extern PackedCalendarDate lbl_806877AC;

extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time);
extern "C" PackedCalendarDate fn_80329FA0(int ordinalDay);

#endif
