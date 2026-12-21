#ifndef COMMON_DEVELOPMENTSWITCHES_H
#define COMMON_DEVELOPMENTSWITCHES_H

#include <stdlib.h>

// The switches of the developers' mvp.ini file. The shipping game ignores the file, so every switch
// is off and every number is the one the code gives.

// The text after a switch's name in the file, or 0 when the file does not have the switch.
inline const char* FindDevelopmentSwitch(const char*)
{
    return 0;
}

// Reads the number that the file has for a switch. False when it has none.
inline bool ReadDevelopmentSwitch(const char* name, int* value)
{
    const char* text = FindDevelopmentSwitch(name);
    if (!text)
        return false;
    *value = atoi(text);
    return true;
}

// Whether the file has the switch and gives it a number other than 0.
inline bool IsDevelopmentSwitchOn(const char* name)
{
    int value;
    return ReadDevelopmentSwitch(name, &value) && value != 0;
}

// The switch's number, or the given one when the file has none.
inline int GetDevelopmentSwitch(const char* name, int value)
{
    ReadDevelopmentSwitch(name, &value);
    return value;
}

#endif
