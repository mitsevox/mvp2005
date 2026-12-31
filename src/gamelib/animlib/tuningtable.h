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

// What a registered member is, and so how its text is read.
enum cTuningMemberType {
    kTuningLabel = 0,       // text for the reader of the file, without a value
    kTuningInt = 1,
    kTuningByte = 2,
    kTuningShort = 3,
    kTuningBool = 4,
    kTuningFloat = 5,
    kTuningString = 6,
    kTuningHash = 7,        // a name, stored as its hash
    kTuningHashEnum = 8,    // the same, one of a list of names
    kTuningByteEnum = 9,    // a number that stands for one of a list, in a byte
    kTuningEnum = 10,       // the same in an int
    kTuningReference = 11,  // the name of a record of certain types, stored as its hash
    kTuningParsable = 12,   // read by the value's own Parse
    kTuningNamedEnum = 13,  // one of a list of names, stored as its place in the list
    kTuningIntTriple = 14,
    kTuningBit = 15,        // one bit of an int, set or cleared
    kTuningGroupStart = 16,
    kTuningGroupEnd = 17,
    kTuningColor = 18       // three numbers up to 255, stored as fractions
};

// Makes room for the members of the record that is being registered.
void AllocateTuningMembers(int capacity);
void FreeTuningMembers();
int LookupTuningType(unsigned int typeId);
void ClearTuningRegistrations();
// Writes the names of the types that the tuning menu lists into a text, with commas between them.
void ListSelectableTuningTypes(char* destination, int* remaining);
void RegisterTuningType(cTunables* record, const char* name);
void RegisterTuningType(cTunables* record, unsigned int typeId);
void RecordTuningMember(const char*, int type, const char*, const char* name,
                        void* value, const char* options, const char*, int length);
void RecordTuningGroupStart(const char*, const char* group);
void RecordTuningGroupEnd(const char*, const char* group);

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
