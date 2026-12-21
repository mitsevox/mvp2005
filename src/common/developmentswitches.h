#ifndef COMMON_DEVELOPMENTSWITCHES_H
#define COMMON_DEVELOPMENTSWITCHES_H

// The switches of the developers' mvp.ini file. The shipping game ignores the file, so every switch
// is off and every number is the one the code gives.

// Reads the number that the file has for a switch. False when it has none.
inline bool ReadDevelopmentSwitch(const char*, int*)
{
    return false;
}

// Whether the file has the switch.
inline bool HasDevelopmentSwitch(const char* name)
{
    int value;
    if (ReadDevelopmentSwitch(name, &value))
        return true;
    return false;
}

// A switch that is on by being there.
inline bool IsDevelopmentSwitchOn(const char* name)
{
    if (HasDevelopmentSwitch(name))
        return true;
    return false;
}

// The switch's number, or the given one when the file has none.
inline int GetDevelopmentSwitch(const char* name, int value)
{
    ReadDevelopmentSwitch(name, &value);
    return value;
}

#endif
