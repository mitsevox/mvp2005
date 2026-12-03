#ifndef ANIMLIB_TUNINGTABLE_H
#define ANIMLIB_TUNINGTABLE_H

#include "gamelib/tunables.h"

class cHashTable;

// One source of named tuning records, with a hash index and its name workspace.
class cTunablesList::Table {
public:
    Table(int capacity, int recordCapacity);
    virtual ~Table();

    cTunables* Find(unsigned int typeId, unsigned int nameHash);
    cTunables* Find(const char* typeName, unsigned int nameHash);
    int FindValue(unsigned int nameHash);

private:
    void AllocateIndex(int capacity);

    struct NameRecord {
        char mName[50];
        char mPad32[2];
        int mMemberIndex;
    };

    cHashTable* mEntries;
    NameRecord* mNames;
    int* mNameIndices;
};

#endif
