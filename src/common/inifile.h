// inifile.h: the options a programmer could set for the whole game in a text file, mvp.ini. Names
// are ours (evidence.tsv); the options' names are EA's.
#ifndef INIFILE_H
#define INIFILE_H

#include <stdlib.h>
#include <string.h>

// The options in the start-up settings file. The shipping game ignores the file: no option is ever
// found, so every switch is off and every number is the one the caller gives.
class cIniFile {
public:
    cIniFile(const char* path, const char* overridePath) {}

    // The text after an option's name in the file, or 0 when the file does not have the option.
    const char* Find(const char* name) const { return 0; }

    // Reads the number that the file has for an option. False when it has none.
    bool Read(const char* name, int* value) const
    {
        const char* text = Find(name);
        if (!text)
            return false;
        *value = atoi(text);
        return true;
    }

    // Whether the file has the option and gives it a number other than 0.
    bool IsOn(const char* name) const
    {
        int value;
        return Read(name, &value) && value != 0;
    }

    // The option's number, or the given one when the file has none.
    int GetInt(const char* name, int value) const
    {
        Read(name, &value);
        return value;
    }

    // The option's number, which may have a fraction, or the given one when the file has none.
    float GetFloat(const char* name, float value) const
    {
        const char* text = Find(name);
        if (text)
            value = atof(text);
        return value;
    }

    // Copies the option's text, or an empty one when the file has none.
    void GetString(const char* name, char* text) const
    {
        const char* found = Find(name);
        if (found)
            strcpy(text, found);
        else
            text[0] = 0;
    }
};

extern cIniFile* lbl_80621580;

#endif
