// inifile.h: the options a programmer could set for the whole game in a text file. Names are ours
// (evidence.tsv); the options' names are EA's.
#ifndef INIFILE_H
#define INIFILE_H

// The options in the start-up settings file. This build reads no file: every option keeps the value
// the caller passes as its default.
class cIniFile {
public:
    cIniFile(const char* path, const char* overridePath) {}

    int GetInt(const char* name, int defaultValue) const { return defaultValue; }
};

extern cIniFile* lbl_80621580;

#endif
