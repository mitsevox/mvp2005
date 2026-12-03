#ifndef ANIMLIB_TUNINGTABLE_H
#define ANIMLIB_TUNINGTABLE_H

#include "gamelib/tunables.h"

class cHashTable;

// File operations used by tuning, from the provider table installed at startup.
class cTuningArchiveAccess {
public:
    virtual char* ReadFile(const char* filename, int memoryFlags, int* size) = 0;
    virtual int FileExists(const char* filename) = 0;
};

// Metadata for one named member while its tuning record is being registered.
struct cTuningMemberRegistration {
    int mType;
    char mName[50];
    void* mValue;
    const char* mOptions;
    int mLength;
};

// One source of named tuning records, with a hash index and its name workspace.
class cTunablesList::Table {
public:
    Table(int capacity, int recordCapacity);
    virtual ~Table();

    cTunables* Find(unsigned int typeId, unsigned int nameHash);
    cTunables* Find(const char* typeName, unsigned int nameHash);
    int FindValue(unsigned int nameHash);
    // Reads bounded text into the named record index.
    void Parse(const char* text, int length);

private:
    void AllocateIndex(int capacity);

    // In progress: the parsed name and the index it resolves to.
    struct NameRecord {
        char mName[50];     // 0x00
        char mPad32[2];    // 0x32..0x33 between the name and index, purpose unresolved
        int mMemberIndex;  // 0x34
    };

    cHashTable* mEntries;
    NameRecord* mNames;
    int* mNameIndices;
};

#endif
