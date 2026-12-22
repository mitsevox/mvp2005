#include "gamelib/tunables.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/animlib/animationprovider.h"
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/animgraph.h"
#include "gamelib/animlib/tuningtable.h"
#include "gamelib/animlib/warpslots.h"
#include "common/animation/animationevent.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "eagl/eaglanim.h"
#include "eagl/skeleton.h"
#include "common/ai/player/player.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "string.h"

extern "C" {
extern const char* lbl_806242C0;
extern const char* lbl_806242A8;
}

// What the records are listed under: the hashes of their class names. The rest of the library's
// variables that are filled in at startup are with them.
unsigned int lbl_8069593C = HashString("cAnimInfo", 0);
COORD3 lbl_80695940 = gZeroCoord3;
int lbl_8069594C = HashString(lbl_806242A8, 0);
cChooseCache gChooseCache;
unsigned int lbl_8069595C = HashString("cConnection", 0);
unsigned int lbl_80695960 = HashString("cConduit", 0);
unsigned int lbl_80695964 = HashString("cTransition", 0);
unsigned int lbl_80695968 = HashString("cAnimation", 0);

// Where a node was in a frame of an animation, kept so that the animation need not be read again.
struct cNodePlace {
    cNodePlace() : mNext(0), mNode(-1) {}
    ~cNodePlace() {}

    short mNext;            // 0x0 the animation's next one, -1 at the end
    short mFrame;           // 0x2
    signed char mNode;      // 0x4 -1 for a free one
    signed char mHeading;   // 0x5
    signed char mHeight;    // 0x6 in inches
    short mX;               // 0x8
    short mZ;               // 0xA
};
cNodePlace lbl_8069596C[1400];

unsigned int lbl_80699B0C = HashString("cState", 0);
unsigned int lbl_80699B10 = HashString("cSubContainer", 0);
// The bones that each layer of a pose moves.
EAGLAnim::BoneMask lbl_80699B14[4];

unsigned int ParsePairs(char* text, int size, cHashTable** map, int keyedPairs,
                        const char* listType, const char* defaultToken);

extern unsigned int lbl_806242B0, lbl_806242B4, lbl_806242B8;
extern int lbl_806242AC;
extern int lbl_80624288;
extern int lbl_80624250;
extern int lbl_80624290;
extern int lbl_80624294;
extern cTunables* lbl_806E9684[165];
extern cTuningMemberRegistration* lbl_80624254;
extern int lbl_806EFC10;
extern unsigned int lbl_806EFC14;
extern int lbl_80624258;
extern int lbl_8062425C;
extern int lbl_806942AC[512];
extern unsigned int lbl_80694AAC[512];
extern cTunablesList* lbl_80624260;
extern cTuningArchiveAccess* lbl_8062426C;
extern int lbl_8062428C;
extern int lbl_80624298;
extern int lbl_8062429C;
extern const char lbl_806057E0[];
extern const char lbl_806057F8[];
extern const char lbl_80605808[];
extern const char lbl_80605814[];
extern const char lbl_80605830[];
extern const char lbl_80605CEC[];
extern const float lbl_806059CC;
extern const char lbl_806059D0[], lbl_806059D8[], lbl_806059E0[], lbl_806059E8[];
extern const char lbl_806059EC[], lbl_806059F0[], lbl_806059FC[];
extern const char lbl_80605A04[], lbl_80605A0C[];
extern const char lbl_80605BB0[], lbl_80605BB8[], lbl_80605BBC[], lbl_80605BCC[];
extern const char lbl_80605BD0[], lbl_80605BDC[], lbl_80605BE8[], lbl_80605BF0[];
extern const char lbl_80605C00[], lbl_80605C0C[], lbl_80605C14[], lbl_80605C24[];
extern const char lbl_80605C30[], lbl_80605C44[];
extern const float lbl_80605BFC;
extern const char lbl_80605C50[], lbl_80605C5C[], lbl_80605C6C[], lbl_80605C7C[];
extern const char lbl_80605CAC[], lbl_80605CB8[], lbl_80605CBC[];
extern const char lbl_80605CC8[], lbl_80605CD4[], lbl_80605CE0[];
extern const char* lbl_80624284;
// The work poses of the two layers, and the hands' bones for both.
extern float* lbl_806242D4[3];
extern int lbl_806242A0;
extern cQuat lbl_806E9928;
extern EAGL::Transform EAGLAnimationBuffer[90];

int LookupTuningType(unsigned int typeId);
void ClearTuningRegistrations();
void RegisterTuningType(cTunables* record, const char* name);
void RegisterTuningType(cTunables* record, unsigned int typeId);
void RecordTuningMember(const char*, int type, const char*, const char* name,
                        void* value, const char* options, const char*, int length);
void RecordTuningGroupStart(const char*, const char* group);
void RecordTuningGroupEnd(const char*, const char* group);
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                    float last, float fraction, cAnimationConnection** connection,
                    cTransition** transition);
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction);

// The smaller of two numbers.
inline float Smaller(float a, float b)
{
    return a > b ? b : a;
}

// The larger of two numbers.
inline float Larger(float a, float b)
{
    return a > b ? a : b;
}

// Registers the record under the hash of its class name.
cTunables::cTunables(const char* name)
{
    RegisterTuningType(this, name);
}

// Registers the record with a precomputed class ID.
cTunables::cTunables(unsigned int typeId)
{
    RegisterTuningType(this, typeId);
}

// The base has no value storage to release.
cTunables::~cTunables()
{
}

// Exposes a Boolean value to the tuning system.
void cTunables::AddBool(const char* name, bool* value, const char* range, const char* def)
{
    AddMember(4, 0, name, value, range, def, 0);
}

// Exposes an integer value with its range and default text.
void cTunables::AddInt(const char* name, int* value, const char* range, const char* def)
{
    AddMember(1, 0, name, value, range, def, 0);
}

// Keeps small integer settings in their existing byte fields.
void cTunables::AddByte(const char* name, char* value, const char* range, const char* def)
{
    AddMember(2, 0, name, value, range, def, 0);
}

// Exposes a floating-point value with its range and default text.
void cTunables::AddFloat(const char* name, float* value, const char* range, const char* def)
{
    AddMember(5, 0, name, value, range, def, 0);
}

// Adds a line of explanatory text without binding a value.
void cTunables::AddLabel(const char* name, const char* text)
{
    AddMember(0, 0, name, 0, 0, text, 0);
}

// Registers text and, when provided, the destination buffer's limit.
void cTunables::AddString(const char* name, char* value, int maxLength, const char* text)
{
    AddMember(6, 0, name, value, text, 0, maxLength);
}

// A named reference accepts records from the supplied types.
void cTunables::AddHash(const char* name, unsigned int* value, const char* typeNames)
{
    AddMember(11, 0, name, value, typeNames, 0, 0);
}

// A name stored as a hash needs no list of type choices.
void cTunables::AddHash(const char* name, unsigned int* value)
{
    AddMember(7, 0, name, value, 0, 0, 0);
}

// The stored value is the selected name's hash.
void cTunables::AddHashEnum(const char* name, unsigned int* value, const char* choices)
{
    AddMember(8, 0, name, value, choices, 0, 0);
}

// Registers an ordinal selection using the four-argument format.
void cTunables::AddEnum(const char* name, int* value, const char* choices, const char* extra)
{
    AddMember(13, 0, name, value, choices, extra, 0);
}

// Stores the chosen item's position in the choice list.
void cTunables::AddEnum(const char* name, int* value, const char* choices)
{
    AddMember(10, 0, name, value, choices, 0, 0);
}

// Preserves a three-integer setting as one entry in the tuning text.
void cTunables::AddIntTriple(const char* name, int* values)
{
    AddMember(14, 0, name, values, 0, 0, 0);
}

// Leaves text conversion to the registered value's parser.
void cTunables::AddParsable(const char* kind, const char* name, cParsable* value,
                            const char* format)
{
    AddMember(12, kind, name, value, format, 0, 0);
}

// Queries the record's name hook before forwarding the member registration.
void cTunables::AddMember(int type, const char* kind, const char* name, void* value,
                         const char* options, const char* def, int length)
{
    RecordTuningMember(GetName(), type, kind, name, value, options, def, length);
}

// Tags have no effect in this build.
void cTunables::SetTag(const char*)
{
}

// Starts a named group within this record's registration.
void cTunables::BeginGroup(const char* group)
{
    RecordTuningGroupStart(GetName(), group);
}

// Closes the corresponding named group.
void cTunables::EndGroup(const char* group)
{
    RecordTuningGroupEnd(GetName(), group);
}

// Exposes an RGB triplet stored as normalized floats.
void cTunables::AddColor(const char* name, COORD3* color)
{
    AddMember(0x12, 0, name, color, 0, 0, 0);
}

// Reserves descriptors for the largest tuning record loaded this session.
void AllocateTuningMembers(int capacity)
{
    lbl_80624254 = new ((cMemHeap*)0) cTuningMemberRegistration[capacity];
}

// Releases the reusable member descriptors at tuning shutdown.
void FreeTuningMembers()
{
    if (lbl_80624254) {
        delete[] lbl_80624254;
        lbl_80624254 = 0;
    }
}

// Registers a type name once, leaving existing registration slots in place.
void RegisterTuningType(cTunables* record, const char* name)
{
    if (!lbl_80624250) {
        for (int i = 0; i < 165; ++i) {
            lbl_806E9684[i] = 0;
            lbl_806EFC10 = 0;
        }
    }
    if (lbl_80624250 < 165 && LookupTuningType(HashString(name, 0)) == -1) {
        lbl_806E9684[lbl_80624250] = record;
        ++lbl_80624250;
    }
}

// Registers a type when the caller already has its class hash.
void RegisterTuningType(cTunables* record, unsigned int typeId)
{
    if (!lbl_80624250) {
        for (int i = 0; i < 165; ++i) {
            lbl_806E9684[i] = 0;
            lbl_806EFC10 = 0;
        }
    }
    if (lbl_80624250 < 165 && LookupTuningType(typeId) == -1) {
        lbl_806E9684[lbl_80624250] = record;
        ++lbl_80624250;
    }
}

// Refreshes the descriptor workspace when the selected record type changes.
int PrepareTuningMembers(unsigned int typeId)
{
    if (lbl_806EFC14 != typeId) {
        int slot = LookupTuningType(typeId);
        if (slot == -1) {
            return 0;
        }
        lbl_806EFC14 = typeId;
        cTunables* record = lbl_806E9684[slot];
        lbl_806EFC10 = 0;
        lbl_80624258 = 1;
        record->Register();
        lbl_80624258 = 0;
    }
    return 1;
}

// Writes a comma-separated list of the registered types that expose a selection name.
void ListSelectableTuningTypes(char* destination, int* remaining)
{
    int first = 1;
    for (int index = 0; index < lbl_80624250; ++index) {
        if (lbl_806E9684[index]->Slot10()) {
            if (!first) {
                *destination++ = ',';
                --*remaining;
            } else {
                first = 0;
            }
            int length = strlen(lbl_806E9684[index]->GetName());
            strncpy(destination, lbl_806E9684[index]->GetName(), length);
            destination += length;
            *remaining -= length;
        }
    }
    *destination = '\0';
}

// Stores one registered value and terminates its bounded name.
void RecordTuningMember(const char*, int type, const char*, const char* name,
                        void* value, const char* options, const char*, int length)
{
    lbl_80624254[lbl_806EFC10].mType = type;
    strncpy(lbl_80624254[lbl_806EFC10].mName, name, sizeof(lbl_80624254[lbl_806EFC10].mName) - 1);
    lbl_80624254[lbl_806EFC10].mName[sizeof(lbl_80624254[lbl_806EFC10].mName) - 1] = '\0';
    lbl_80624254[lbl_806EFC10].mValue = value;
    lbl_80624254[lbl_806EFC10].mOptions = options;
    lbl_80624254[lbl_806EFC10].mLength = length;
    ++lbl_806EFC10;
}

// Starts a group in the registration workspace without binding a value.
void RecordTuningGroupStart(const char*, const char* group)
{
    lbl_80624254[lbl_806EFC10].mType = 16;
    strcpy(lbl_80624254[lbl_806EFC10].mName, group);
    lbl_80624254[lbl_806EFC10].mValue = 0;
    lbl_80624254[lbl_806EFC10].mOptions = 0;
    lbl_80624254[lbl_806EFC10].mLength = 0;
    ++lbl_806EFC10;
}

// Marks the end of a named group in the registration workspace.
void RecordTuningGroupEnd(const char*, const char* group)
{
    lbl_80624254[lbl_806EFC10].mType = 17;
    strcpy(lbl_80624254[lbl_806EFC10].mName, group);
    lbl_80624254[lbl_806EFC10].mValue = 0;
    lbl_80624254[lbl_806EFC10].mOptions = 0;
    lbl_80624254[lbl_806EFC10].mLength = 0;
    ++lbl_806EFC10;
}

// Reuses a named record when present, or creates one from its registered type.
cTunables* FindOrCreateTuningRecord(unsigned int typeId, unsigned int nameHash,
                                   cTunablesList::Table* table)
{
    cTunables* result = 0;
    if (PrepareTuningMembers(typeId)) {
        int index = 0;
        int found = 0;
        int registered = LookupTuningType(typeId);
        if (registered != -1) {
            if (lbl_806E9684[registered]) {
                lbl_806E9684[registered]->Slot6();
            }
            cTunables* current = table->Find(typeId, nameHash);
            if (current) {
                result = current;
                found = 1;
            }
        }
        while (!found && index != lbl_80624250) {
            cTunables* record = lbl_806E9684[index];
            if (record && typeId == record->GetTypeId()) {
                found = 1;
                result = lbl_806E9684[index]->Create();
            }
            ++index;
        }
    }
    return result;
}

// Resolves a registered member name within the requested type's workspace.
int FindTuningMemberIndex(unsigned int typeId, const char* name)
{
    int found = 0;
    int index = 0;
    if (PrepareTuningMembers(typeId)) {
        while (!found && index != lbl_806EFC10) {
            if (strcmp(lbl_80624254[index].mName, name) == 0) {
                found = 1;
            } else {
                ++index;
            }
        }
    }
    if (!found) {
        index = -1;
    }
    return index;
}

// Clears registered pointers while preserving the number of assigned slots.
void ClearTuningRegistrationSlots()
{
    for (int index = 0; index < lbl_80624250; ++index)
        lbl_806E9684[index] = 0;
}

// Finds the registration slot by asking each occupied record for its class ID.
int FindRegisteredTuningType(unsigned int typeId)
{
    for (int index = 0; index < lbl_80624250; ++index) {
        cTunables* record = lbl_806E9684[index];
        if (record && typeId == record->GetTypeId()) {
            return index;
        }
    }
    return -1;
}

// Caches registry lookups, using the secondary slots when the first bucket is occupied.
int LookupTuningType(unsigned int typeId)
{
    unsigned int bucket = (typeId + ((int)typeId >> 15)) & 0xff;
    if (lbl_8062425C) {
        lbl_8062425C = 0;
        for (int i = 0; i < 512; ++i) {
            lbl_806942AC[i] = -1;
        }
    }
    int index = lbl_806942AC[bucket];
    if (index == -1) {
        index = FindRegisteredTuningType(typeId);
        if (index == -1) {
            return -1;
        }
        lbl_806942AC[bucket] = index;
        lbl_80694AAC[bucket] = typeId;
        return index;
    }
    if (lbl_80694AAC[bucket] == typeId) {
        return index;
    }
    for (int i = 255; i < 512; ++i) {
        if (lbl_80694AAC[i] == typeId) {
            return lbl_806942AC[i];
        }
        if (lbl_806942AC[i] == -1) {
            index = FindRegisteredTuningType(typeId);
            if (index != -1) {
                lbl_80694AAC[i] = typeId;
                lbl_806942AC[i] = index;
            }
            return index;
        }
    }
    return -1;
}

// Starts with no archive or record tables open.
cTunablesList::cTunablesList()
    : mDefault(0), mFallback(0), mPrimary(0), mSecondary(0), mArchive(0)
{
}

// Table and archive cleanup is handled before destroying the list.
cTunablesList::~cTunablesList()
{
}

// Releases record tables and clears the registration list before deleting the singleton.
void cTunablesList::Shutdown()
{
    CloseArchive();
    ClearOverrides();
    delete mDefault;
    mDefault = 0;
    ClearTuningRegistrations();
    delete lbl_80624260;
    lbl_80624260 = 0;
}

// Initializes the tuning list and its member workspace on first access.
cTunablesList* cTunablesList::Get()
{
    if (!lbl_80624260) {
        lbl_80624260 = new ((cMemHeap*)0) cTunablesList;
        lbl_80624260->OpenArchive(lbl_806057E0);
        int membersAllocated = lbl_80624254 ? 1 : 0;
        if (!membersAllocated) {
            AllocateTuningMembers(lbl_80624288);
        }
    }
    return lbl_80624260;
}

// Opens an archive only when the tuning file provider can find it.
void cTunablesList::OpenArchive(const char* name)
{
    mArchive = 0;
    if (lbl_8062426C->FileExists(name)) {
        FILESYS_addbigsync(name, 0, 0, &mArchive);
    }
}

// Closes the backing archive when the list holds a handle.
void cTunablesList::CloseArchive()
{
    if (mArchive)
        FILESYS_delbigsync(mArchive, 100);
}

// Loads the base file first and reads the companion table only after it succeeds.
int cTunablesList::LoadDefaultTables()
{
    int status = LoadTable(lbl_806057F8, mDefault, lbl_8062428C);
    if (status) {
        status = LoadTable(lbl_80605808, mDefault, lbl_8062429C);
    }
    return status;
}

// Loads the fallback table once, using its separate allocation heap.
int cTunablesList::LoadFallback()
{
    int status = 0;
    if (!mFallback) {
        cMemHeap* previousHeap = gMainHeap;
        gMainHeap = lbl_8061A5A8;
        status = LoadTable(lbl_80605814, mFallback, lbl_80624298);
        gMainHeap = previousHeap;
    }
    return status;
}

// Loads records into the first override table, using its own capacity.
int cTunablesList::LoadPrimary(const char* name)
{
    return LoadTable(name, mPrimary, lbl_80624290);
}

// Loads records into the second override table, using its own capacity.
int cTunablesList::LoadSecondary(const char* name)
{
    return LoadTable(name, mSecondary, lbl_80624294);
}

// Loads the text of a named tuning table and allocates its index on demand.
int cTunablesList::LoadTable(const char* name, Table*& table, int capacity)
{
    char path[128] = "";
    if (!mArchive) {
        strcpy(path, "datafile/");
    }
    strcat(path, name);
    int size;
    char* source = lbl_8062426C->ReadFile(path, 0x100, &size);
    if (source) {
        char* text = source;
        int length = size;
        if (mArchive) {
            length = unpacksize(source);
            text = new ((cMemHeap*)0x100) char[length + 0x400];
            text[unpack(source, text)] = '\0';
        }
        if (!table) {
            ReplaceTable(table, capacity);
        }
        if (table) {
            table->Parse(text, length);
        }
        if (mArchive) {
            delete[] text;
        }
        MEM_free(source);
    }
    return 1;
}

// Replaces a table with an empty index and fresh space for its name records.
void cTunablesList::ReplaceTable(Table*& table, int capacity)
{
    if (table) {
        delete table;
        table = 0;
    }
    table = new ((cMemHeap*)0) Table(capacity, lbl_80624288);
}

// Removes the fallback table if one was opened.
void cTunablesList::ClearFallback()
{
    if (mFallback) {
        delete mFallback;
        mFallback = 0;
    }
}

// Releases the first table in the lookup order.
void cTunablesList::ClearPrimary()
{
    delete mPrimary;
    mPrimary = 0;
}

// Releases the second table in the lookup order.
void cTunablesList::ClearSecondary()
{
    delete mSecondary;
    mSecondary = 0;
}

// Discards the second override and prepares a fresh table at the same capacity.
void cTunablesList::ResetSecondary()
{
    if (mSecondary)
        delete mSecondary;
    mSecondary = 0;
    ReplaceTable(mSecondary, lbl_80624294);
}

// Clears the three tables that can override the default records.
void cTunablesList::ClearOverrides()
{
    ClearFallback();
    ClearPrimary();
    ClearSecondary();
}

// Searches tables in priority order using the class name and a prehashed record name.
cTunables* cTunablesList::Find(const char* typeName, unsigned int nameHash)
{
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeName, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeName, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeName, nameHash);
    if (!result && mDefault)
        result = mDefault->Find(typeName, nameHash);
    return result;
}

// Looks up a record by both hashes, optionally omitting the default table.
cTunables* cTunablesList::Find(unsigned int typeId, unsigned int nameHash, int omitDefault)
{
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeId, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeId, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeId, nameHash);
    if (!omitDefault && !result && mDefault)
        result = mDefault->Find(typeId, nameHash);
    return result;
}

// Hashes the caller's record name before searching each available table.
cTunables* cTunablesList::Find(unsigned int typeId, const char* name)
{
    unsigned int nameHash = HashString(name, 0);
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeId, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeId, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeId, nameHash);
    if (!result && mDefault)
        result = mDefault->Find(typeId, nameHash);
    return result;
}

// Searches the active tables in priority order when the key or its record is missing.
int cTunablesList::FindValue(unsigned int nameHash)
{
    cTunables* value = 0;
    if (mPrimary)
        value = (cTunables*)mPrimary->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mSecondary)
        value = (cTunables*)mSecondary->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mFallback)
        value = (cTunables*)mFallback->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mDefault)
        value = (cTunables*)mDefault->FindValue(nameHash);
    return (int)value;
}

// Creates a unique-key index for the table's tuning records.
void cTunablesList::Table::AllocateIndex(int capacity)
{
    mEntries = new ((cMemHeap*)0) cHashTable(capacity, 0, 0, lbl_80605830, 96);
}

// Prepares the hash index and allocates the per-table member-name workspace.
cTunablesList::Table::Table(int capacity, int recordCapacity)
{
    AllocateIndex(capacity);
    mNames = new ((cMemHeap*)0) NameRecord[recordCapacity];
    mNameIndices = new ((cMemHeap*)0) int[recordCapacity];
}

// Destroys the indexed records and releases the table and its name workspace.
cTunablesList::Table::~Table()
{
    int count = mEntries->GetCount();
    for (int index = 0; index < count; ++index)
        delete (cTunables*)mEntries->GetFirstValueAt(index);
    delete mEntries;
    mEntries = 0;
    if (mNames)
        delete[] mNames;
    if (mNameIndices)
        delete[] mNameIndices;
    mNames = 0;
    mNameIndices = 0;
}

// Clears the current tuning records from the registration index.
void ClearTuningRegistrations()
{
    ClearTuningRegistrationSlots();
}

// Looks up a named record after verifying that the requested class is registered.
cTunables* cTunablesList::Table::Find(unsigned int typeId, unsigned int nameHash)
{
    const unsigned int typeCapacity = 165;
    if ((unsigned int)LookupTuningType(typeId) < typeCapacity) {
        int first, second;
        if (mEntries->FindValues(first, second, nameHash))
            return (cTunables*)first;
    }
    return 0;
}

// Uses the registered class hash for a lookup requested by class name.
cTunables* cTunablesList::Table::Find(const char* typeName, unsigned int nameHash)
{
    return Find(HashString(typeName, 0), nameHash);
}

// Returns the first stored word for a name hash.
int cTunablesList::Table::FindValue(unsigned int nameHash)
{
    return mEntries->GetFirstValue(nameHash);
}

// The base record supplies no action for this hook.
void cTunables::Slot6()
{
}

// The base record supplies no action for this hook.
void cTunables::CopyOwnedDataTo(cTunables*)
{
}

// A record without derived state needs no reset here.
void cTunables::Slot8()
{
}

// The base record supplies no action for this hook.
void cTunables::Slot9()
{
}

// The base record supplies no value for this hook.
int cTunables::Slot10()
{
    return 0;
}

// The angles are kept in radians, but the matrix is made from degrees.
void cSceneObject::BuildTransform()
{
    float degrees = 57.295776f;
    const COORD3& position = GetPosition();
    if (mUseQuat) {
        mTransform.BuildSQT(mScale.x, mScale.y, mScale.z, mQuat.x, mQuat.y, mQuat.z, mQuat.w,
                            position.x, position.y, position.z);
    } else {
        const COORD3& angles = mAngles;
        mTransform.BuildSRT(mScale.x, mScale.y, mScale.z, angles.x * degrees, angles.y * degrees,
                            angles.z * degrees, position.x, position.y, position.z);
    }
}

// Transforms all four components through the staged point operation.
void cSceneObject::TransformLocalPoint(const COORD4* input, COORD4* output)
{
    if (!mMatrixValid)
        BuildTransform();
    COORD4 point = *input;
    COORD4 result = *output;
    mTransform.TransformPoint(point, result);
    *output = result;
}

// Applies the placement matrix's three-component point operation.
void cSceneObject::TransformLocalPoint(const COORD3* input, COORD3* output)
{
    if (!mMatrixValid)
        BuildTransform();
    mTransform.TransformPoint(*input, *output);
}

// Records a complete translation in the pose stream.
void cSceneObject::SavePosition(unsigned int** stream)
{
    COORD3* position = (COORD3*)*stream;
    *position++ = mPosition;
    *stream = (unsigned int*)position;
}

// Records the active rotation representation without converting it.
void cSceneObject::SaveRotation(unsigned int** stream)
{
    if (mUseQuat) {
        const cQuat& quat = mQuat;
        *(float*)(*stream)++ = quat.x;
        *(float*)(*stream)++ = quat.y;
        *(float*)(*stream)++ = quat.z;
        *(float*)(*stream)++ = quat.w;
    } else {
        COORD3* angles = (COORD3*)*stream;
        *angles++ = mAngles;
        *stream = (unsigned int*)angles;
    }
}

// Sets the per-record workspace capacity before loading any tables.
void ConfigureTuningMemberCapacity(int capacity)
{
    lbl_80624288 = capacity;
    AllocateTuningMembers(capacity);
}

// An empty event list owns no entry array.
cAnimationEventList::cAnimationEventList()
    : mCount(0), mEntries(0)
{
}

// Releases the list's separately allocated marker records.
cAnimationEventList::~cAnimationEventList()
{
    delete[] mEntries;
}

// Fills in where each limb is just before its event is handled.
void cAnimationEventList::DispatchEvents(cWarpObject* target, const int* indices, int count,
                                         cNodeSource* nodes, cLibNode* listener)
{
    int boundary = lbl_8062427C;
    for (int i = 0; i < count; ++i) {
        if (indices[i] == -1) {
            listener->HandleEvent(boundary, 0, 0);
        } else if (indices[i] == -2) {
            listener->HandleEvent(boundary, 0, 1);
        } else {
            cAnimationEvent* event = GetEvent(indices[i]);
            if (event) {
                cAnimationTransformEvent* placed = event->GetTransformEvent();
                if (nodes && placed) {
                    COORD3 position;
                    if (placed->UseLimbTransform()) {
                        cQuat orientation;
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0,
                                       (COORD4*)&orientation);
                        placed->SetOrientation(orientation);
                        placed->SetPosition(position);
                    } else {
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0, 0);
                        placed->SetPosition(position);
                    }
                }
                event->Dispatch(target, listener, mEntries[indices[i]].mTime,
                                mEntries[indices[i]].mDuration);
            }
        }
    }
}

// Returns the tuning record for the event stored at this index.
cAnimationEvent* cAnimationEventList::GetEvent(int index)
{
    cTunablesList* list = cTunablesList::Get();
    return (cAnimationEvent*)list->Find(mEntries[index].mEventType, mEntries[index].mName, 0);
}

// Finds the first event of a requested type.
int cAnimationEventList::FindEventType(unsigned int type)
{
    for (int index = 0; index < mCount; ++index) {
        if (mEntries[index].mEventType == type) {
            return index;
        }
    }
    return -1;
}

// Sends the event's code and record to the playback target and optional listener.
void cAnimationEvent::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, GetEventType(), this, 1, listener);
}

// Restores the standard rate, with looping and mirroring disabled.
void cAnimPlaybackSettings::Reset()
{
    mLoop = 0;
    mDataRate = lbl_806059CC;
    mMirror = false;
}

// Keeps the active playback settings when no override record is present.
void cAnimPlaybackSettings::CopyFrom(const cAnimPlaybackSettings* other)
{
    if (other) {
        *this = *other;
    }
}

// Does nothing in this build.
void cAnimationEventList::Slot8037E738(cWarpObject*)
{
}

// Registers the record and starts with no event markers.
cAnimInfo::cAnimInfo()
    : cTunables(lbl_8069593C)
{
}

// Exposes the playback options and the available types for event registration.
void cAnimInfo::Register()
{
    AddByte(lbl_806059D0, &mPlayback.mLoop, lbl_806059D8, 0);
    AddBool(lbl_806059E0, &mPlayback.mMirror, lbl_806059E8, lbl_806059EC);
    AddFloat(lbl_806059F0, &mPlayback.mDataRate, lbl_806059FC, 0);
    char tags[2000];
    int remaining = sizeof(tags);
    ListSelectableTuningTypes(tags, &remaining);
    AddParsable(lbl_80605A04, lbl_80605A0C, &mEvents, tags);
}

// The event list releases its markers before the tuning record goes away.
cAnimInfo::~cAnimInfo()
{
}

// The tuning system uses the main heap for a new playback settings record.
cTunables* cAnimInfo::Create()
{
    return new (gMainHeap) cAnimInfo;
}

// Finds the playback settings for a named animation.
cAnimInfo* cAnimInfo::Find(unsigned int nameHash)
{
    return (cAnimInfo*)cTunablesList::Get()->Find(lbl_8069593C, nameHash, 0);
}

// Resets playback values without disturbing the event list.
void cAnimInfo::Slot6()
{
    mPlayback.Reset();
}

// Starts empty, for the body of one player.
cAnimationNode::cAnimationNode(cWarpObject* pose, int unk862, cTPScene* scene,
                               cChooseContext* context)
    : mPose(pose), mUnk862(unk862), mScene(scene), mContext(context)
{
    mActive = 0;
    mPosing = 0;
    Reset();
}

// Stops playing and forgets the state.
void cAnimationNode::Reset()
{
    mState = 0;
    mKindId = 0;
    mUnk83C = 0;
    mLockedState = 0;
    mStateConnection = 0;
    mConnection = 0;
    mTransitionDue = 0;
    mTransition = 0;
    SetActive(0);
    mSlot = 0;
    mEventIndex = -1;
    mBlend.Clear();
    mBlend.mElapsed = 0.0f;
    mPlaybackIndex = -1;
    ClearSlots();
    mHeading = 0.0f;
    mSlotAge = -1;
    mPlaybacks.mCount = 0;
    mSavedPlaybacks.mCount = 0;
    mUnk85C = 0;
}

// The pose goes back to the bare skeleton when the node starts to play, and lets go of its
// animations when it stops.
void cAnimationNode::SetActive(int active)
{
    if (active && !mActive) {
        if (!mUnk862)
            mPose->ResetPose();
    } else if (!mUnk862 && !active) {
        mPose->Begin(0);
        mPose->Finish(0);
    }
    mActive = active;
}

// Clears the pose's second set of animations when the posing stops.
void cAnimationNode::SetPosing(int posing)
{
    if (posing && !mPosing && !mUnk862) {
        // Nothing is left here: the start of the posing needs no work.
    } else if (!mUnk862 && !posing && mPosing) {
        mPose->Begin(cWarpObject::kAlternateBank);
        mPose->Finish(cWarpObject::kAlternateBank);
    }
    mPosing = posing;
}

// Lets go of every animation the pose uses, in both of its sets.
void cAnimationNode::ReleaseAnimations()
{
    mPose->Begin(0);
    mPose->Finish(0);
    lbl_806242AC = 1;
    mPose->Begin(cWarpObject::kAlternateBank);
    mPose->Finish(cWarpObject::kAlternateBank);
    lbl_806242AC = 0;
}

// An empty slot plays nothing, so it does not bend anything either.
void cAnimationNode::Slot::SetInUse(int inUse)
{
    mInUse = inUse;
    if (!inUse) {
        mChoice.mFit.mHasOffset = 0;
        mChoice.mFit.mHasRate = 0;
        mChoice.mFit.mHasTurn = 0;
    }
}

// The two shares make 1. When the blend is over, the slot blended from is free again. Before the
// blend starts, the share it starts from is stored, but the interpolated one replaces it at once.
void cAnimationNode::UpdateBlend(float* weights)
{
    float weight;
    float fraction;
    if (mBlend.mDuration != 0.0f)
        fraction = mBlend.mElapsed / mBlend.mDuration;
    else
        fraction = 1.0f;
    if (fraction <= 0.0f)
        weight = mBlend.mFrom;
    if (fraction >= 1.0f)
        weight = mBlend.mTo;
    else
        weight = lbl_80624274->Interpolate(mBlend.mFrom, mBlend.mTo, mBlend.mFromSlope,
                                           mBlend.mToSlope, fraction);
    weights[1] = weight;
    weights[0] = 1.0f - weight;
    if (weights[0] == 0.0f || fraction == 1.0f)
        mSlots[(mSlot + 2) % 3].SetInUse(0);
}

// The player's debug page shows these: weight, name, time and frame rate.
int cAnimationNode::ListPlaybacks(char** lines, int capacity)
{
    int i;
    for (i = 0; i < mSavedPlaybacks.mCount && i < capacity; ++i) {
        bool flip = mSavedPlaybacks.mEntries[i].mInfo->IsMirrored() || mContext->Unk80256EBC();
        sprintf(lines[i], "%d%%%%%s - %x(%#5.1f) r:%.1f",
                (int)(mSavedPlaybacks.mEntries[i].mWeight * 100.0f), flip ? "(flip)" : "",
                mSavedPlaybacks.mEntries[i].mAnimName,
                mSavedPlaybacks.mEntries[i].mFraction * 100.0f,
                mSavedPlaybacks.mEntries[i].mInfo->GetDataRate());
    }
    return i;
}

// The pose lets go of the animations that were not used.
void cAnimationNode::FinishPose(int flags)
{
    mPose->Finish(flags);
}

// Shows what LoadPlaybacks read back. A second body only does so while the context asks for it.
void cAnimationNode::ShowSavedPose()
{
    if (!mUnk862)
        mPose->Begin(cWarpObject::kAlternateBank);
    if (!mUnk862 || !mContext->Unk80256BB0() || (mContext->IsUnk71CPositive() && mUnk862 == 1))
        mPose->Pose(mSavedPlaybacks.mEntries, mSavedPlaybacks.mCount,
                    cWarpObject::kAlternateBank | 2, mUnk862);
}

// Words and half words of a stream that a caller keeps the position in.
inline void WriteWord(unsigned int** stream, unsigned int value)
{
    *(*stream)++ = value;
}

inline void WriteHalf(unsigned int** stream, unsigned short value)
{
    *(*(unsigned short**)stream)++ = value;
}

// Fractions and weights take 16 bits each. The pointer's lowest bit holds mAbsTrans.
void cAnimationNode::SavePlaybacks(unsigned int** stream)
{
    unsigned int* out = *stream;
    unsigned int** cursor = &out;
    const float angleScale = 10430.06f;
    int count = mPlaybacks.mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        float fraction = playback->mFraction;
        unsigned int info = (unsigned int)playback->mInfo;
        info |= playback->mAbsTrans;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        float weight = playback->mWeight;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        int angles = 0;
        if (!mUnk862) {
            short heading = (short)(AngleBetween(playback->mHeading, 0.0f) * angleScale);
            short turned = (short)(AngleBetween(playback->mTurned, 0.0f) * angleScale);
            angles = (unsigned short)heading | (turned << 16);
        }
        WriteWord(cursor, playback->mAnimName);
        WriteWord(cursor, info);
        WriteHalf(cursor, (int)(fraction * 65535.0f));
        WriteHalf(cursor, (int)(weight * 65535.0f));
        if (!mUnk862)
            WriteWord(cursor, angles);
    }
    *stream = out;
}

// Reads what SavePlaybacks wrote. The list tells how many there are.
void cAnimationNode::LoadPlaybacks(unsigned int** stream, cPlaybackList* list)
{
    int count = list->mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const float fractionScale = 1.0f / 65535.0f;
    const float angleScale = 1.0f / 10430.06f;
    cWarpPlayback* playback = list->mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        unsigned int animName = *(*stream)++;
        unsigned int info = *(*stream)++;
        unsigned int packed = *(*(unsigned short**)stream)++;
        float fraction = packed * fractionScale;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        packed = *(*(unsigned short**)stream)++;
        float weight = packed * fractionScale;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        short heading = 0;
        short turned = 0;
        if (!mUnk862) {
            int angles = *(*stream)++;
            heading = angles;
            turned = angles >> 16;
        }
        playback->mAnimName = animName;
        playback->mAbsTrans = info & 1;
        playback->mInfo = (cAnimInfo*)(info & ~1);
        playback->mFraction = fraction;
        playback->mWeight = weight;
        if (!mUnk862) {
            playback->mHeading = heading * angleScale;
            playback->mTurned = turned * angleScale;
        }
        playback->mStarted = 1;
        playback->mLastFraction = playback->mFraction;
        playback->mMoveWeight = 0.0f;
        playback->mFrameTime = 0.0f;
    }
}

// None of the three plays any longer.
void cAnimationNode::ClearSlots()
{
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(0);
}

// The slot before the current one, around the ring of three.
unsigned int cAnimationNode::GetPreviousAnimationKind()
{
    unsigned int kind = 0;
    if (mSlots[(mSlot + 2) % 3].GetInUse())
        kind = mSlots[(mSlot + 2) % 3].mKindId;
    return kind;
}

// Asks the state's chooser for an animation and copies the state's settings beside it.
int cAnimationNode::LoadSlot(unsigned int state, Slot* slot, cChooseContext* context, int b, int c)
{
    SetSlotAge((mSlot + 1) % 3);
    cState* record = FindState(state);
    cChoice choice;
    slot->mChooser = (cChooser*)cTunablesList::Get()->FindValue(record->GetChooserListName());
    if (!slot->mChooser->Choose(&choice, context, b, c) || !choice.mAssetCount)
        return 0;
    slot->mKindId = state;
    slot->mTime = 0.0f;
    slot->SetInUse(0);
    slot->mChoice = choice;
    int warpCount = record->mWarpCount;
    slot->mWarpCount = warpCount;
    for (int i = 0; i < Slot::kWarpCount; ++i) {
        if (i < warpCount) {
            int warp = cTunablesList::Get()->FindValue(record->mWarpNames[i]);
            if (warp != -1)
                slot->mWarps[i] = (cAnimationWarp*)warp;
        } else {
            slot->mWarps[i] = 0;
        }
    }
    slot->mAbsTrans = record->mAbsTrans;
    slot->mStarted = 0;
    return 1;
}

// Loads the slot after the current one, for the player's own context.
int cAnimationNode::LoadNextSlot(unsigned int state)
{
    return LoadSlot(state, &mSlots[(mSlot + 1) % 3], mContext, 0, 0);
}

// Makes the slot after the current one the current one and works out where in its animation to
// start: some frames in, at one of its events, or as far as the previous animation has got.
void cAnimationNode::StartSlot(float offset, unsigned int state, int mode, unsigned int fromEvent,
                               unsigned int toEvent)
{
    if (!state)
        return;
    if (!mTransitionDue)
        mSlot = (mSlot + 1) % 3;
    mEventIndex = -1;
    Slot* slot = &mSlots[mSlot];
    cState* record = FindState(state);
    slot->SetInUse(1);
    mSlots[(mSlot + 1) % 3].SetInUse(0);
    slot->mTime = 0.0f;
    slot->mStarted = 0;
    if (fromEvent) {
        cChoice choice;
        if (slot->mChooser->ChooserSlot12(&choice, mContext, fromEvent))
            slot->mChoice = choice;
    }
    bool atEvent = toEvent && toEvent != lbl_806242B0;
    if (offset != 0.0f || atEvent || mode > 1) {
        if (slot->mChoice.mAssetCount > 0) {
            cAnimation* animation = slot->mChoice.mAssets[0]->GetAsset()->GetAnimation();
            if (animation) {
                float eventTime;
                float duration;
                float frames = animation->GetFrameCount();
                if (atEvent) {
                    cAnimationEventList& events = animation->GetAnimInfo()->GetEvents();
                    int index = events.FindEventType(toEvent);
                    if (index == -1)
                        offset = 0.0f;
                    else
                        offset += events.GetEventTime(index);
                    if (mode > 1) {
                        eventTime = events.GetEventTime(index);
                        duration = events.GetEventDuration(index);
                    }
                } else if (mode > 1) {
                    duration = frames;
                }
                if (mode > 1) {
                    float part;
                    if (fromEvent == lbl_806242B0) {
                        part = mSlots[(mSlot + 2) % 3].mTime;
                    } else {
                        cAnimation* previous = mSlots[(mSlot + 2) % 3]
                                                   .mChoice.mAssets[0]
                                                   ->GetAsset()
                                                   ->GetAnimation();
                        cAnimationEventList& events = previous->GetAnimInfo()->GetEvents();
                        int index = events.FindEventType(fromEvent);
                        float previousTime = events.GetEventTime(index);
                        float previousDuration = events.GetEventDuration(index);
                        if (previousDuration < 1.0f)
                            previousDuration = 1.0f;
                        part = (mSlots[(mSlot + 2) % 3].mTime * previous->GetFrameCount() -
                                previousTime) /
                               previousDuration;
                    }
                    if (mode == 3)
                        part = 1.0f - part;
                    offset += duration * part;
                }
                if (frames > 0.0f)
                    slot->mTime = offset / (frames - 1.0f);
            }
        }
    }
    mState = record;
    if (record)
        SetAnimationCode(record->mActionState);
    else
        SetAnimationCode(lbl_80624280);
    mKindId = state;
    mPlaybackIndex = -1;
    mLockedState = 0;
    mConnection = 0;
    mStateConnection = 0;
    mTransition = 0;
}

// Keeps what StartState and GoToState change.
void cAnimationNode::Save(SavedState* saved)
{
    saved->mActive = mActive;
    saved->mStateConnection = mStateConnection;
    saved->mConnection = mConnection;
    saved->mTransition = mTransition;
    saved->mUnk83C = mUnk83C;
    saved->mTransitionDue = mTransitionDue;
    saved->mNextSlot = mSlots[(mSlot + 1) % 3];
    saved->mSlot = mSlot;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    const Slot* slot = mSlots;
    for (int i = 0; i < 3; ++i, ++slot)
        saved->mInUse[i] = slot->mInUse;
}

// Puts all of it back.
void cAnimationNode::Restore(const SavedState* saved)
{
    SetActive(saved->mActive);
    mStateConnection = saved->mStateConnection;
    mConnection = saved->mConnection;
    mTransition = saved->mTransition;
    mUnk83C = saved->mUnk83C;
    mTransitionDue = saved->mTransitionDue;
    mSlot = saved->mSlot;
    mSlots[(mSlot + 1) % 3] = saved->mNextSlot;
    mSlots[mSlot].mChoice.mFit.mHasOffset = saved->mHasOffset;
    mSlots[mSlot].mChoice.mFit.mHasRate = saved->mHasRate;
    mSlots[mSlot].mChoice.mFit.mHasTurn = saved->mHasTurn;
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(saved->mInUse[i]);
}

// When the new state has nothing to play, the old one goes on.
bool cAnimationNode::StartState(float frames, unsigned int state, int lock)
{
    bool started = true;
    if (state) {
        SavedState saved;
        Save(&saved);
        if (frames == 0.0f) {
            for (int i = 0; i < 3; ++i)
                mSlots[i].SetInUse(0);
        }
        SetActive(1);
        mStateConnection = 0;
        mConnection = 0;
        mUnk83C = 0;
        if (LoadNextSlot(state)) {
            StartSlot(0.0f, state, 0, 0, 0);
            mUnk83C = state;
            mLockedState = lock ? state : 0;
            mBlend.mFrom = 0.0f;
            mBlend.mTo = 1.0f;
            mBlend.mElapsed = 0.0f;
            if (frames != 0.0f) {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = frames * (1.0f / 60.0f);
            } else {
                mSlots[(mSlot + 2) % 3].SetInUse(0);
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = 0.0f;
            }
        } else {
            started = false;
            Restore(&saved);
        }
    } else {
        Reset();
    }
    return started;
}

// Goes through the events of an animation, its start and its end, for the first one between two
// moments (fractions of it) or after them that one of the connections has a transition for.
// Without one the first connection is taken. Returns how many frames after last it comes.
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                     float last, float fraction, cAnimationConnection** connection,
                     cTransition** transition)
{
    int i = 0;
    if (!count) {
        *connection = 0;
        *transition = 0;
        return 0.0f;
    }
    cTransition* foundTransition = 0;
    cAnimationConnection* found = 0;
    float frames = -1.0f;
    float start = 0.0f;
    float end = 0.0f;
    float time = 0.0f;
    cAnimationEventList& events = info->GetEvents();
    int eventCount = events.GetCount();
    for (i = -1; !found && i <= eventCount; ++i) {
        unsigned int type;
        float timeEnd;
        if (frames < 0.0f) {
            frames = lbl_80624278->QueryAnimationDuration(animName) - 1.0f;
            start = last * frames;
            end = fraction * frames;
        }
        if (i == -1) {
            type = lbl_806242B0;
            time = 0.0f;
            timeEnd = frames;
        } else if (i == eventCount) {
            type = lbl_806242B4;
            time = frames - 2.0f;
            timeEnd = time;
        } else {
            type = events.GetEventType(i);
            time = events.GetEventTime(i);
            timeEnd = time + events.GetEventDuration(i);
        }
        for (int j = 0; j < count && !found; ++j) {
            cTransition* option = ((cAnimationConnection*)connections[j])->GetTransition(type);
            if (option) {
                if (time > end) {
                    foundTransition = option;
                    found = (cAnimationConnection*)connections[j];
                } else if (timeEnd >= start && option->GetBlendStart() > 0) {
                    time = start;
                    foundTransition = option;
                    found = (cAnimationConnection*)connections[j];
                }
            }
        }
    }
    if (!found && count)
        found = (cAnimationConnection*)connections[0];
    if (connection)
        *connection = found;
    if (transition)
        *transition = foundTransition;
    time -= start;
    return time;
}

// The connection's transition for the start of an animation. Without one it is the transition of the
// last event between two moments (fractions of the animation) that has one with a blend start set.
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction)
{
    cTransition* transition = connection->GetTransition(lbl_806242B0);
    if ((!transition || transition->GetBlendStart() <= 0) && info) {
        float frames = -1.0f;
        float start = 0.0f;
        float end = 0.0f;
        cAnimationEventList& events = info->GetEvents();
        int i = events.GetCount();
        while (!transition && i--) {
            transition = connection->GetTransition(events.GetEventType(i));
            if (!transition || transition->GetBlendStart() > 0) {
                if (frames < 0.0f) {
                    frames = lbl_80624278->QueryAnimationDuration(animName);
                    start = last * frames;
                    end = fraction * frames;
                }
                float time = events.GetEventTime(i);
                if (time < end) {
                    float timeEnd = time + events.GetEventDuration(i);
                    if (timeEnd < start)
                        transition = 0;
                } else {
                    transition = 0;
                }
            } else {
                transition = 0;
            }
        }
    }
    return transition;
}

// The connection from the current animation to the one in the next slot; without one of its own,
// the state's.
void cAnimationNode::FindSlotConnection()
{
    cAnimation* current = mSlots[mSlot].mChoice.mAssets[0]->GetAsset()->GetAnimation();
    cAnimAsset* next = mSlots[(mSlot + 1) % 3].mChoice.mAssets[0]->GetAsset();
    mConnection = current->FindConnection((unsigned int)next);
    if (!mConnection)
        mConnection = mStateConnection;
}

// Loads the state a second time and lets the next frame blend to it.
void cAnimationNode::RepeatState()
{
    mStateConnection = FindStateConnection(mState, mKindId);
    if (LoadNextSlot(mKindId)) {
        FindSlotConnection();
        if (mPlaybackIndex != -1) {
            const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
            mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                              playback.mLastFraction, playback.mFraction);
        }
        mTransitionDue = 1;
    }
}

// Loads the state the connection leads to, or finds the connection the state's animation reaches
// first. When there is nothing to play, everything stays as it was.
int cAnimationNode::GoToState(cAnimationConnection* connection)
{
    int loaded = 1;
    SavedState saved;
    Save(&saved);
    SetActive(1);
    mConnection = 0;
    if (connection) {
        mStateConnection = connection;
    } else {
        cTunables* connections[4];
        const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
        int count = mState->FindConnections(mUnk83C, connections, 4);
        if (playback.mLastFraction <= playback.mFraction) {
            FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                           playback.mLastFraction, playback.mFraction, &mStateConnection,
                           &mTransition);
        } else {
            if (playback.mLastFraction < 1.0f)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               playback.mLastFraction, 1.0f, &mStateConnection, &mTransition);
            if (!mTransition)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               0.0f, playback.mFraction, &mStateConnection, &mTransition);
        }
    }
    if (mStateConnection) {
        if (!LoadNextSlot(mStateConnection->GetDestination(mUnk83C, mContext))) {
            loaded = 0;
        } else {
            FindSlotConnection();
            if (!mTransitionDue && mConnection->HasBlendTransitions()) {
                const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
                mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                                  playback.mLastFraction, playback.mFraction);
                if (mTransition)
                    mTransitionDue = 1;
            }
        }
    } else {
        loaded = LoadNextSlot(mUnk83C);
        if (loaded && (mState->mSnapDefault || FindStateConnection(mState, mKindId)))
            mTransitionDue = 1;
    }
    if (!loaded)
        Restore(&saved);
    return loaded;
}

// Asks the state for one connection with that key. It counts only if it really leads there.
cAnimationConnection* cAnimationNode::FindStateConnection(cState* from, unsigned int to)
{
    if (!from)
        from = cState::Find(to);
    cAnimationConnection* connection;
    if (from->FindConnections(to, (cTunables**)&connection, 1) && connection &&
        connection->GetDestination(mUnk83C, mContext) == to)
        return connection;
    return 0;
}

// A state that cannot be reached leaves the one asked for before it.
bool cAnimationNode::SetState(unsigned int state, bool lock, unsigned int connection)
{
    if (state) {
        if (!mKindId || (mPlaybackIndex == -1 && !mLockedState))
            return StartState(0.0f, state, 0);
        unsigned int previous = mUnk83C;
        if (previous != state) {
            if (!mLockedState || mLockedState == state) {
                mUnk83C = state;
                if (!GoToState(connection ? cConnection::Find(connection) : 0)) {
                    mUnk83C = previous;
                    return false;
                }
                mLockedState = lock ? state : 0;
            } else {
                return false;
            }
        }
    } else {
        Reset();
    }
    return true;
}

// Blends as the transition says; without one, over four frames.
void cAnimationNode::StartTransition(cTransition* transition)
{
    if (mUnk83C && mState) {
        float duration = 0.0f;
        int function = 0;
        float offset;
        int start;
        unsigned int state;
        if (mStateConnection) {
            state = mStateConnection->GetDestination(mUnk83C, mContext);
            LoadNextSlot(state);
        } else {
            state = mUnk83C;
        }
        if (transition) {
            transition->GetBlend(&duration, &offset, &start, &function);
            StartSlot(offset, state, start, transition->GetFromEvent(), transition->GetToEvent());
        } else {
            StartSlot(0.0f, state, 0, 0, 0);
        }
        mBlend.mFrom = 0.0f;
        mBlend.mTo = 1.0f;
        if (transition) {
            if (function == 1) {
                mBlend.mToSlope = 1.0f;
                mBlend.mFromSlope = 1.0f;
            } else {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
            }
            mBlend.mDuration = duration * (1.0f / 60.0f);
            mBlend.mElapsed = 0.0f;
        } else {
            mBlend.mFromSlope = 0.0f;
            mBlend.mDuration = 4.0f / 60.0f;
            mBlend.mToSlope = 0.0f;
            mBlend.mElapsed = 0.0f;
        }
    }
}

// The end of an animation starts the next state; other events do when the connection has a
// transition for them.
void cAnimationNode::HandleEvent(int event, void* payload, int value)
{
    if (mTransitionDue)
        return;
    if (event == lbl_8062427C) {
        mTransition = 0;
        if (mConnection && mConnection->HasTransitionNames())
            mTransition = mConnection->GetTransition(lbl_806242B4);
        if (mTransition || (mStateConnection && !value) || mKindId != mUnk83C) {
            mTransitionDue = 1;
        } else {
            cAnimationConnection* connection = FindStateConnection(mState, mKindId);
            if (connection) {
                GoToState(connection);
                mTransitionDue = 1;
                if (mConnection && mConnection->HasTransitionNames())
                    mTransition = mConnection->GetTransition(lbl_806242B4);
                else
                    mTransition = 0;
            }
        }
    } else {
        RaiseEvent(this, event, payload, value, 0);
        if (mConnection && mConnection->HasTransitionNames()) {
            mTransition = mConnection->GetTransition(((cTunables*)payload)->GetTypeId());
            if (mTransition)
                mTransitionDue = 1;
        }
    }
    if (mTransitionDue)
        mContext->Unk8024DB58(event, payload, value);
}

// The animations count by their share of the player's movement.
float cAnimationNode::GetTimeToEvent(unsigned int event, int ignoreRate)
{
    float lengths[4];
    float weights[4];
    cAnimInfo* infos[4];
    float frame = 0.0f;
    float length = 0.0f;
    int first = -1;
    for (int i = 0; i < mPlaybacks.mCount; ++i) {
        if (mPlaybacks.mEntries[i].mMoveWeight != 0.0f) {
            if (first < 0)
                first = i;
            infos[i - first] = mPlaybacks.mEntries[i].mInfo;
            weights[i - first] = mPlaybacks.mEntries[i].mMoveWeight;
            lengths[i - first] =
                lbl_80624278->QueryAnimationDuration(mPlaybacks.mEntries[i].mAnimName) - 1.0f;
            cAnimationEventList& events = infos[i - first]->GetEvents();
            int index = events.FindEventType(event);
            if (index < 0)
                return -1.0f;
            length += lengths[i - first] * weights[i - first];
            frame += events.GetEventTime(index) * weights[i - first];
        }
    }
    float time = frame - length * mPlaybacks.mEntries[first].mFraction;
    time /= infos[0]->GetDataRate();
    if (!ignoreRate && time > 0.0f && mPlaybacks.mEntries[first].mFit.mHasRate) {
        float end = frame / length;
        float from = Larger(mPlaybacks.mEntries[first].mFit.mRateStart,
                            mPlaybacks.mEntries[first].mFraction);
        float to = Smaller(mPlaybacks.mEntries[first].mFit.mRateEnd, end);
        if (from < to - 0.0001f) {
            float part = (to - from) / (end - mPlaybacks.mEntries[first].mFraction);
            time *= part * mPlaybacks.mEntries[first].mFit.mRate;
        }
    }
    return time;
}

// Goes on after *last. An event counts if the average of when it comes in the animations, as a
// fraction of each, is between from and to; one at the end of the animation needs includeEnd.
int cAnimationNode::FindEvents(float from, float to, const float* lengths, const float* weights,
                               cAnimInfo** infos, int count, int* last, int* found, int,
                               int* foundCount, int includeEnd)
{
    int anyPlaced = 0;
    int done = 0;
    cAnimationEventList* lists[4];
    int index;
    for (index = 0; index < count; ++index)
        lists[index] = &infos[index]->GetEvents();
    for (index = *last + 1; index < lists[0]->GetCount() && !done; ++index) {
        float fraction = 0.0f;
        float total = 0.0f;
        float time;
        for (int i = 0; i < count && !done; ++i) {
            if (index < lists[i]->GetCount()) {
                time = lists[i]->GetEventTime(index);
                if (time >= 0.0f && time <= lengths[i]) {
                    fraction += time / lengths[i] * weights[i];
                    total += weights[i];
                }
            }
        }
        if (total > 0.0f)
            fraction /= total;
        else
            fraction = 2.0f;
        if (*last >= 0 || fraction >= from) {
            if (fraction <= to || (includeEnd && fraction <= 1.0f)) {
                found[(*foundCount)++] = index;
                *last = index;
                if (lists[0]->GetEvent(index)->GetTransformEvent())
                    anyPlaced = 1;
            } else {
                done = 1;
            }
        }
    }
    return anyPlaced;
}

// The state record with this name hash.
cState* cAnimationNode::FindState(unsigned int state)
{
    return cState::Find(state);
}

// Supplies the heading in radians for comparing animation directions.
float cAnimationNode::GetHeading()
{
    return mHeading;
}

// Updates the heading used by animation selection.
void cAnimationNode::SetHeading(float heading)
{
    mHeading = heading;
}

// An idle node counts as empty.
float cAnimationNode::GetAnimationTime(int entry)
{
    switch (entry) {
    case 1:
        entry = (mSlot + 1) % 3;
        break;
    case 2:
        entry = (mSlot + 2) % 3;
        break;
    case 0:
    default:
        entry = mSlot;
        break;
    }
    float time = mActive && mSlots[entry].GetInUse() ? mSlots[entry].mTime : -1.0f;
    return time;
}

// How many animations the last update played.
int cAnimationNode::GetPlaybackCount()
{
    return mPlaybacks.mCount;
}

// Only looks at the first animation, whatever the count.
int cAnimationNode::HasAbsoluteTranslation()
{
    int count = mPlaybacks.mCount;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i) {
        if (playback->mAbsTrans)
            return 1;
    }
    return 0;
}

// The choosers read it through the player.
void cAnimationNode::SetSlotAge(int slot)
{
    if (slot == mSlot)
        mSlotAge = 0;
    else if (slot == (mSlot + 2) % 3)
        mSlotAge = 2;
    else if (slot == (mSlot + 1) % 3)
        mSlotAge = 1;
    else
        mSlotAge = -1;
}

// A zero input leaves the current animation selection code in place.
void cAnimationNode::SetAnimationCode(int code)
{
    if (code) {
        mAnimationCode = code;
    }
}

// The short form selects with the two optional inputs cleared.
int cChooser::Choose(cChoice* choice, cChooseContext* context, int b, int c)
{
    return Choose(choice, context, 0, b, c, 0);
}

// A named animation may be stored directly or in a subcontainer.
cAnimAsset* cAnimAsset::Find(unsigned int nameHash)
{
    const char* typeName = "cAnimation";
    cAnimAsset* asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    if (!asset) {
        typeName = "cSubContainer";
        asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    }
    return asset;
}

// Only the owners need clearing.
cChooseCache::cChooseCache()
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot)
        mEntries[slot].mContext = 0;
}

// Looks up the partner stored at this owner's requested index.
cChooseContext* cChooseCache::Get(cChooseContext* context, int index)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            return mEntries[slot].mPartners[index];
        }
    }
    return 0;
}

// Reuses an owner's entry, takes an empty one, or replaces the first entry.
int cChooseCache::Remember(cChooseContext* context, int count, cChooseContext* const* partners)
{
    int selected = -1;
    int slot = 0;
    for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
        if (mEntries[slot].mContext == context) {
            selected = slot;
        }
    }
    slot = 0;
    if (selected < 0) {
        for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
            if (!mEntries[slot].mContext) {
                selected = slot;
            }
        }
        if (selected < 0) {
            selected = 0;
        }
    }
    for (int index = 0; index < count; ++index) {
        mEntries[selected].mPartners[index] = partners[index];
    }
    mEntries[selected].mCount = count;
    mEntries[selected].mContext = context;
    return 1;
}

// Releases the owner's entry for the next selection.
void cChooseCache::Forget(cChooseContext* context)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            mEntries[slot].mContext = 0;
        }
    }
}

// Checks each live entry for the partner and returns its owner.
cChooseContext* cChooseCache::FindOwner(cChooseContext* partner)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext) {
            for (int index = 0; index < mEntries[slot].mCount; ++index) {
                if (mEntries[slot].mPartners[index] == partner) {
                    return mEntries[slot].mContext;
                }
            }
        }
    }
    return 0;
}

// Registers the connection and initializes its shared boundary-state names.
cConnection::cConnection() : cAnimationConnection(lbl_8069595C)
{
    lbl_806242B0 = HashString(lbl_80605BB0, 0);
    lbl_806242B4 = HashString(lbl_80605BB8, 0);
    lbl_806242B8 = HashString(lbl_80605BBC, 0);
    mHasBlendTransitions = mTransitionsResolved = mDestination = 0;
}

// Exposes the fields the tuning registry can load.
void cConnection::Register()
{
    AddHash(lbl_80605BCC, &mDestination);
    AddParsable(lbl_80605BD0, lbl_80605BDC, &mTransitions, 0);
}

// Allocates a new record on the main heap.
cTunables* cConnection::Create()
{
    return new (gMainHeap) cConnection;
}

// Finds a registered connection by its name hash.
cConnection* cConnection::Find(unsigned int name)
{
    return (cConnection*) cTunablesList::Get()->Find(lbl_8069595C, name, 0);
}

// Finds the first transition name registered for this key.
unsigned int cConnection::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the connection's blend metadata only on first use.
void cConnection::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(cTransition::GetTypeName());
        int count = transitions.Count();
        mHasBlendTransitions = 0;
        int index = count - 1;
        if (count) {
            do {
                cTransition* transition = (cTransition*)transitions.GetAt(index);
                mHasBlendTransitions = transition->GetBlendStart() > 0;
            } while (!mHasBlendTransitions && index--);
        }
    }
}

// Resolves transition names before checking for an explicit blend start.
int cConnection::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConnection::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConnection::Slot8()
{
    mTransitionsResolved = 0;
}

// Starts with empty transition and chooser caches.
cConduit::cConduit() : cAnimationConnection(lbl_80695960)
{
    mHasBlendTransitions = mTransitionsResolved = 0;
    mChooser = 0;
}

// Exposes the fields the tuning registry can load.
void cConduit::Register()
{
    AddParsable(lbl_80605BD0, lbl_80605BDC, &mTransitions, 0);
    AddParsable(lbl_80605BE8, lbl_80605BE8, &mPaths, 0);
    AddHash(lbl_80605BF0, &mChooserName);
}

// Allocates a new record on the main heap.
cTunables* cConduit::Create()
{
    return new (gMainHeap) cConduit;
}

// Finds the first transition name registered for this key.
unsigned int cConduit::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the conduit blend metadata only on first use.
void cConduit::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(cTransition::GetTypeName());
        int count = transitions.Count();
        mHasBlendTransitions = 0;
        int index = count - 1;
        if (count) {
            do {
                cTransition* transition = (cTransition*)transitions.GetAt(index);
                mHasBlendTransitions = transition->GetBlendStart() > 0;
            } while (!mHasBlendTransitions && index--);
        }
    }
}

// Resolves transition names before checking for an explicit blend start.
int cConduit::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConduit::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConduit::Slot8()
{
    mTransitionsResolved = 0;
}

// Asks the chooser where to go: to the state it picks, or else along the path for this key.
unsigned int cConduit::GetDestination(unsigned int key, cChooseContext* context)
{
    if (!mChooser)
        mChooser = (cChooser*)cTunablesList::Get()->FindValue(mChooserName);
    cChoice choice;
    mChooser->Choose(&choice, context, 0, 0);
    if (choice.mAssetCount != 1)
        return mPaths.GetNameHash(key, 0);
    return choice.mAssets[0]->GetState()->mNameHash;
}

// Starts with no transition markers and zero blend timing.
cTransition::cTransition() : cTunables(lbl_80695964)
{
    mToOffset = 0.0f;
    mBlendDuration = 0.0f;
    mBlendFunction = 0;
    mBlendStart = 0;
    mToEvent = 0;
    mFromEvent = 0;
}

// Exposes the fields the tuning registry can load.
void cTransition::Register()
{
    AddHash(lbl_80605C00, &mFromEvent);
    AddHash(lbl_80605C0C, &mToEvent);
    AddFloat(lbl_80605C14, &mBlendDuration, 0, 0);
    AddFloat(lbl_80605C24, &mToOffset, 0, 0);
    AddInt(lbl_80605C30, &mBlendFunction, 0, 0);
    AddInt(lbl_80605C44, &mBlendStart, 0, 0);
}

// Allocates a new record on the main heap.
cTunables* cTransition::Create()
{
    return new (gMainHeap) cTransition;
}

// Returns the four settings that control blend timing.
void cTransition::GetBlend(float* duration, float* offset, int* start, int* function)
{
    *duration = mBlendDuration;
    *offset = mToOffset;
    *start = mBlendStart;
    *function = mBlendFunction;
}

// Starts without a name, a connection or a known length.
cAnimation::cAnimation() : cAnimAsset(lbl_80695968)
{
    mFirstPlace = -1;
    mFrameCount = 0;
    mConnectionsResolved = 0;
    mFlag1D = 0;
    mAnimName = 0;
    mAnimInfo = 0;
}

// Registers the two animation identifiers and its keyed connection list.
void cAnimation::Register()
{
    AddHash(lbl_80605C50, &mAnimName);
    AddHash(lbl_80605C5C, &mAnimFullName);
    AddParsable(lbl_80605C6C, lbl_80605C7C, &mConnections, 0);
}

// Releases the connection list with the record.
cAnimation::~cAnimation()
{
}

// Invalidates cached connection resolution.
void cAnimation::Slot8()
{
    mConnectionsResolved = 0;
}

// The registry creates animation records on the main heap.
cTunables* cAnimation::Create()
{
    return new (gMainHeap) cAnimation;
}

// Copies the whole record; both share the connection list.
void cAnimation::CopyTo(cAnimation* destination)
{
    *destination = *this;
}

// Resolves the connection keys and binds the animation metadata on demand.
void cAnimation::ResolveConnections()
{
    if (!mConnectionsResolved) {
        cAnimPairList& connections = mConnections;
        connections.Resolve(cConnection::GetTypeName());
        mConnectionsResolved = 1;
        mAnimInfo = cAnimInfo::Find(mAnimFullName);
        cHashTable* map = connections.mMap;
        if (map) {
            cAnimationRegistryMapper mapper;
            map->RemapHashes(mapper);
        }
    }
}

// Asks the game for the animation's length the first time.
int cAnimation::GetFrameCount()
{
    if (!mConnectionsResolved)
        ResolveConnections();
    if (!mFrameCount)
        mFrameCount = (int)lbl_80624278->QueryAnimationDuration(GetAnimName());
    return mFrameCount;
}

// Resolves connection names before looking for a keyed edge.
cConnection* cAnimation::FindConnection(unsigned int key)
{
    ResolveConnections();
    return (cConnection*)mConnections.Get(key, 0);
}

// Gives the name, the settings and the fit of the animation. It is always one record.
int cAnimation::Describe(cWarpPlayback* playback, int capacity)
{
    if (capacity) {
        playback->mAnimName = GetAnimName();
        playback->mInfo = GetAnimInfo();
        playback->mEvents = &playback->mInfo->GetEvents();
        return 1;
    }
    return 0;
}

// Starts without connections or warps, in the default action state.
cState::cState() : cAnimRecord(lbl_80699B0C)
{
    mWarpCount = 0;
    mConnectionsResolved = 0;
    mActionState = lbl_80624280;
    mAbsTrans = false;
    mSnapDefault = false;
    mIsGameState = false;
    mNameHash = 0;
}

// Links state properties and owned record lists to the tuning parser.
void cState::Register()
{
    AddBool(lbl_80605CAC, &mIsGameState, 0, 0);
    AddParsable(lbl_80605BE8, lbl_80605BE8, &mPairs, 0);
    AddHash(lbl_80605BF0, &mChooserListName);
    AddParsable(lbl_80605CB8, lbl_80605CBC, this, 0);
    AddBool(lbl_80605CC8, &mAbsTrans, lbl_806059E8, lbl_806059EC);
    AddBool(lbl_80605CD4, &mSnapDefault, lbl_806059E8, lbl_806059EC);
    AddEnum(lbl_80605CE0, &mActionState, lbl_80624284, 0);
}

// Releases the connection list with the record.
cState::~cState()
{
}

// Looks up an animation state by its record-name hash.
cState* cState::Find(unsigned int nameHash)
{
    return (cState*)cTunablesList::Get()->Find(lbl_80699B0C, nameHash, 0);
}

// The registry creates graph states on the main heap.
cTunables* cState::Create()
{
    return new (gMainHeap) cState;
}

// Copies the whole record; CopyOwnedDataTo then gives the copy its own lists.
void cState::CopyTo(cState* destination)
{
    *destination = *this;
}

// Copies the connection list so both states own their maps.
void cState::CopyOwnedDataTo(cTunables* destination)
{
    static_cast<cState*>(destination)->mPairs.CopyFrom(mPairs);
}

// Returns the resolved connections for a state key.
int cState::FindConnections(unsigned int key, cTunables** connections, int capacity)
{
    if (!mConnectionsResolved) {
        mConnectionsResolved = 1;
        cAnimPairList& pairs = mPairs;
        pairs.Resolve(GetName());
    }
    return mPairs.Collect(key, connections, capacity);
}

// Appends comma-separated warp names while this state has room to store them.
void cState::Parse(const char* text, int size)
{
    const char* name;
    int length;
    while (SplitToken(&text, &size, ',', &name, &length), length) {
        if (mWarpCount < 3) {
            unsigned int hash = HashString(name, length);
            mWarpNames[mWarpCount++] = hash;
        }
    }
}

// Reads "name, name, ..." or, when keyedPairs is set, "key, name, key, name, ...". The name listed
// under defaultToken is not put in the table; its hash is returned. Everything after a # is left
// out.
unsigned int ParsePairs(char* text, int size, cHashTable** map, int keyedPairs, const char*,
                        const char* defaultToken)
{
    const char* cursor = text;
    int remaining = size;
    const char* token;
    int length;
    const char* name;
    int nameLength;
    unsigned int defaultName = 0;
    int count = 0;
    int defaultLength = 0;
    char* comment = strchr(text, '#');
    if (comment)
        *comment = 0;
    while (SplitToken(&cursor, &remaining, ',', &token, &length), length)
        ++count;
    if (count) {
        if (keyedPairs && (count & 1) == 0)
            count >>= 1;
        if (defaultToken) {
            defaultLength = strlen(defaultToken);
            if (count == 1) {
                cursor = text;
                remaining = size;
                SplitToken(&cursor, &remaining, ',', &token, &length);
                if (defaultLength == length && !strncmp(token, defaultToken, defaultLength)) {
                    SplitToken(&cursor, &remaining, ',', &name, &nameLength);
                    defaultName = HashString(name, nameLength);
                }
            }
        }
        if (!defaultName) {
            if (*map) {
                delete *map;
                *map = 0;
            }
            *map = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100))
                cHashTable(count, (cMemHeap*)((unsigned int)gMainHeap | 0x100), 1, lbl_80605CEC, 100);
            cursor = text;
            remaining = size;
            for (;;) {
                SplitToken(&cursor, &remaining, ',', &token, &length);
                if (length) {
                    if (!keyedPairs) {
                        (*map)->SetEntry(0, 0, token, length);
                    } else {
                        SplitToken(&cursor, &remaining, ',', &name, &nameLength);
                        if (defaultToken && defaultLength == length &&
                            !strncmp(token, defaultToken, defaultLength))
                            defaultName = HashString(name, nameLength);
                        else
                            (*map)->SetEntry(HashString(name, nameLength), 0, token, length);
                    }
                } else {
                    break;
                }
            }
        }
    }
    if (comment)
        *comment = '#';
    return defaultName;
}

// Starts without a default name, resolved animation or keyed entries.
cAnimPairList::cAnimPairList()
{
    mMap = 0;
    mDefaultName = 0;
    mDefault = 0;
}

// Replaces the map when the copied list has one and copies its default record.
void cAnimPairList::CopyFrom(const cAnimPairList& input)
{
    if (input.mMap) {
        if (mMap) {
            delete mMap;
            mMap = 0;
        }
        mMap = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100))
            cHashTable(*input.mMap, (cMemHeap*)0x100, lbl_80605CEC, 170);
    }
    mDefaultName = input.mDefaultName;
    mDefault = input.mDefault;
}

// Releases the pair list's lookup table.
cAnimPairList::~cAnimPairList()
{
    if (mMap) {
        for (int index = 0; index < mMap->GetCount(); ++index) {
            mMap->GetFirstValueAt(index);
        }
        delete mMap;
        mMap = 0;
    }
}

// Reads the keyed paths and retains the default by name until resolution.
void cAnimPairList::Parse(const char* text, int size)
{
    mDefaultName = ParsePairs(const_cast<char*>(text), size, &mMap, 1, "cPathList", lbl_806242C0);
}

// Uses the stored name hash before it is resolved to an animation record.
unsigned int cAnimPairList::GetNameHash(unsigned int key, int offset)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (count && count > offset) {
            int nameHash;
            int value;
            index += offset;
            mMap->GetValues(nameHash, value, index);
            return nameHash;
        }
    }
    return mDefaultName;
}

// A key can name several animations. An absent entry uses the default.
cAnimAsset* cAnimPairList::Get(unsigned int key, int offset)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (count && count > offset) {
            int nameHash;
            int value;
            index += offset;
            mMap->GetValues(nameHash, value, index);
            return (cAnimAsset*)value;
        }
    }
    return mDefault;
}

// Copies this key's record pointers up to the supplied capacity, if nonzero.
int cAnimPairList::Collect(unsigned int key, cTunables** records, int capacity)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (capacity && count > capacity)
            count = capacity;
        for (int i = 0; i < count; ++i) {
            int name, record;
            mMap->GetValues(name, record, index);
            records[i] = (cTunables*)record;
            ++index;
        }
        return count;
    }
    *records = mDefault;
    return mDefault != 0;
}

// An unparsed list has no keyed entries.
int cAnimPairList::Count()
{
    return mMap ? mMap->GetCount() : 0;
}

// Looks up an entry directly when the caller already has an index.
cAnimAsset* cAnimPairList::GetAt(int index)
{
    cAnimAsset* asset;
    if (!mMap) {
        asset = mDefault;
    } else {
        int nameHash;
        int value;
        mMap->GetValues(nameHash, value, index);
        asset = (cAnimAsset*)value;
    }
    return asset;
}

// Resolves names for one record class and preserves any entries it cannot supply.
void cAnimPairList::Resolve(const char* typeName)
{
    cTunablesList* list = cTunablesList::Get();
    if (mMap) {
        int index = mMap->GetCount();
        while (index) {
            --index;
            int nameHash;
            int value;
            mMap->GetValues(nameHash, value, index);
            value = (int)list->Find(typeName, nameHash);
            if (value)
                mMap->SetValues(nameHash, value, index);
        }
    }
    cAnimAsset* defaultAsset = (cAnimAsset*)list->Find(typeName, mDefaultName);
    if (defaultAsset)
        mDefault = defaultAsset;
}

// A subcontainer resolves its chooser list on first use.
cSubContainer::cSubContainer() : cAnimAsset(lbl_80699B10), mChooserList(0)
{
}

// Exposes the chooser-list name used when the subcontainer is first opened.
void cSubContainer::Register()
{
    AddHash(lbl_80605BF0, &mChooserListName);
}

// Finds the container's chooser on first use and passes the question on to it.
int cSubContainer::Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d)
{
    if (!mChooserList)
        mChooserList = (cChooser*)cTunablesList::Get()->FindValue(mChooserListName);
    int result = 0;
    cChoice picked;
    if (mode == kChooseUpdate)
        result = mChooserList->ChooserSlot13(&picked, context);
    else if (mode == kChooseFirst)
        result = mChooserList->Choose(&picked, context, b, c);
    else if (mode == kChooseAgain)
        result = mChooserList->ChooserSlot14(&picked, context);
    else
        result = mChooserList->ChooserSlot12(&picked, context, d);
    if (result)
        *choice = picked;
    return result;
}

// The registry creates subcontainer records on the main heap.
cTunables* cSubContainer::Create()
{
    return new (gMainHeap) cSubContainer;
}

// Copies the chooser too, so the copy does not look it up again.
void cSubContainer::CopyTo(cSubContainer* destination)
{
    *destination = *this;
}

// The container keeps nothing of the name it was found by.
void cSubContainer::Slot8()
{
}

// How much of a part of the animation, from rangeStart to rangeEnd, a step covers makes the
// time that the step takes at another speed.
float GetRateFactor(float start, float step, float rangeStart, float rangeEnd, float rate)
{
    if (start < rangeEnd && start + step > rangeStart) {
        float end = Smaller(start + step, rangeEnd);
        float begin = Larger(start, rangeStart);
        float part = (end - begin) / step;
        part = 1.0f - part + part / rate;
        return part;
    }
    return 1.0f;
}

// Shares the offset and the turn out over their parts of the animation.
void GetFitStep(const cChoiceFit* fit, COORD3* offset, float* turn, float start, float step)
{
    float end = start + step;
    if (fit->mHasOffset && end > fit->mOffsetStart) {
        float part = 0.0f;
        if (start < fit->mOffsetEnd) {
            float last = Smaller(end, fit->mOffsetEnd);
            float first = Larger(start, fit->mOffsetStart);
            part = (last - first) / (fit->mOffsetEnd - fit->mOffsetStart);
        }
        *offset = Scale(fit->mOffset, part);
    }
    if (fit->mHasTurn && end > fit->mTurnStart) {
        float part = 0.0f;
        if (start < fit->mTurnEnd) {
            float last = Smaller(end, fit->mTurnEnd);
            float first = Larger(start, fit->mTurnStart);
            part = (last - first) / (fit->mTurnEnd - fit->mTurnStart);
        }
        *turn = part * fit->mTurn;
    }
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, 0, 0, 0, flags);
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, COORD3* position, COORD3* angles, COORD3* unk, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, position, angles, unk, flags);
}

// All poses, this player's and the shared ones, start as the bare skeleton stands.
void cWarpObject::ResetPose()
{
    mSkeleton->GetStillPose(lbl_806242D4[0], 0);
    mSkeleton->GetStillPose(lbl_806242D4[1], 0);
    mSkeleton->GetStillPose(mPose, 0);
    mSkeleton->GetStillPose(mShownPose, 0);
}

// Goes through both sets of slots without a visible effect.
void cWarpObject::PoseSlot9()
{
    int i;
    for (i = 0; i < kSlotCount; ++i) {
    }
    for (i = 0; i < kSlotCount; ++i) {
    }
}

// The shared poses go away with the first player that does.
cWarpObject::~cWarpObject()
{
    if (mPose) {
        delete[] mPose;
        mPose = 0;
    }
    if (mShownPose) {
        delete[] mShownPose;
        mShownPose = 0;
    }
    delete[] lbl_806242D4[0];
    delete[] lbl_806242D4[1];
    delete[] lbl_806242D4[2];
    lbl_806242D4[0] = 0;
    lbl_806242D4[1] = 0;
    lbl_806242D4[2] = 0;
    ReleaseAll();
}

// Each pass starts with all marks clear in its selected bank.
void cWarpObject::ClearSlotMarks(int flags)
{
    Slot* slots = mSlots;
    if (flags & kAlternateBank) {
        slots = mAlternateSlots;
    }
    for (int index = 0; index < kSlotCount; ++index) {
        slots[index].mMarked = 0;
    }
}

// Runs at the end of a pose, so an animation that is no longer played gives its memory back.
void cWarpObject::ReleaseUnmarked(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked && slots[i].mKey) {
            lbl_80624278->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
        }
    }
}

// Prefers a free slot to one whose animation was not used in this pose.
int cWarpObject::TakeSlot(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mKey) {
            slots[i].mMarked = 1;
            return i;
        }
    }
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked) {
            lbl_80624278->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mMarked = 1;
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
            return i;
        }
    }
    return -1;
}

// Returns -1 if the bank has no entry for the key.
int cWarpObject::MarkSlotByKey(int flags, unsigned int key, float)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int index = 0; index < kSlotCount; ++index) {
        if (key == slots[index].mKey) {
            slots[index].mMarked = 1;
            return index;
        }
    }
    return -1;
}

// The slots are marked as the animations are found again.
void cWarpObject::Begin(int flags)
{
    if (flags & kAlternateBank)
        mUnk10 = 0;
    else
        mUnk10 = 1;
    ClearSlotMarks(flags);
    mPosedParts = 0;
}

// A bone's place in a pose: its scale, its rotation as a quaternion and its position, each in
// four of the twelve numbers.
inline void SetBoneScale(float* pose, int bone, const COORD3& scale)
{
    pose += bone * 12;
    pose[0] = scale.x;
    pose[1] = scale.y;
    pose[2] = scale.z;
}

inline void SetBoneRotation(float* pose, int bone, const cQuat& rotation)
{
    pose += bone * 12 + 4;
    pose[0] = rotation.x;
    pose[1] = rotation.y;
    pose[2] = rotation.z;
    pose[3] = rotation.w;
}

inline void SetBonePosition(float* pose, int bone, const COORD3& position)
{
    pose += bone * 12 + 8;
    pose[0] = position.x;
    pose[1] = position.y;
    pose[2] = position.z;
}

inline void GetBonePosition(const float* pose, int bone, COORD3* position)
{
    pose += bone * 12 + 8;
    position->x = pose[0];
    position->y = pose[1];
    position->z = pose[2];
}

// After the second set the hands' bones go back as they were before it.
void cWarpObject::Finish(int flags)
{
    ReleaseUnmarked(flags);
    if ((flags & kAlternateBank) && mPosedParts) {
        int rightCount = lbl_80624278->Unk802CB790();
        int leftCount = lbl_80624278->Unk802CB7A8();
        if (mPosedParts & 1) {
            MEM_copy(&lbl_806242D4[0][lbl_80624278->GetRightThumbNodeIndex() * 12], lbl_806242D4[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&lbl_806242D4[0][lbl_80624278->GetLeftThumbNodeIndex() * 12],
                     &lbl_806242D4[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
        if (mPosedParts & 2) {
            MEM_copy(&lbl_806242D4[1][lbl_80624278->GetRightThumbNodeIndex() * 12], lbl_806242D4[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&lbl_806242D4[1][lbl_80624278->GetLeftThumbNodeIndex() * 12],
                     &lbl_806242D4[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
    }
}

// The eyes come from the first two of the player's points, the hat from the other two.
void cWarpObject::PlaceFace(int hatOnly)
{
    cChooseContext* context = mContext;
    if (!hatOnly) {
        COORD3 left;
        COORD3 right;
        context->GetChoicePoint0(&left);
        context->GetChoicePoint1(&right);
        ScaleBy(left, 4.235f);
        ScaleBy(right, 4.235f);
        SetBonePosition(mShownPose, lbl_80624278->GetLeftEyeNodeIndex(), left);
        SetBonePosition(mShownPose, lbl_80624278->GetRightEyeNodeIndex(), right);
    }
    int hat = lbl_80624278->GetHatNodeIndex();
    if (hat != -1) {
        COORD3 scale;
        context->GetChoicePoint2(&scale);
        SetBoneScale(mShownPose, hat, scale);
        if (!context->IsUnk71CPositive()) {
            COORD3 position;
            context->GetChoicePoint3(&position);
            ScaleBy(position, 4.235f);
            SetBonePosition(mShownPose, hat, position);
            SetBoneRotation(mShownPose, hat, lbl_806E9928);
        }
    }
}

// An animation that finds no slot is still timed: mMissing keeps its length.
int cWarpObject::LoadAnimations(int flags, cWarpPlayback* playbacks, int count, int* slots)
{
    int alternate = flags & kAlternateBank;
    int found = 1;
    Slot* bank = alternate ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < count; ++i)
        slots[i] = MarkSlotByKey(flags, playbacks[i].mAnimName, playbacks[i].mFraction);
    for (i = 0; i < count; ++i) {
        if (slots[i] < 0) {
            int slot = TakeSlot(flags);
            if (slot < 0) {
                found = 0;
                mMissing.mDuration = 0.0f;
                mMissing.mAnimation = 0;
                mMissing.mAuxiliary = 0;
                mMissing.mKey = playbacks[i].mAnimName;
                cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                if (events.GetCount()) {
                    float time = events.GetEventTime(events.GetCount() - 1);
                    mMissing.mDuration = (int)(time + 1.0f);
                }
            } else {
                bank[slot].mDuration = 0.0f;
                bank[slot].mAnimation = 0;
                bank[slot].mAuxiliary = 0;
                lbl_80624278->AcquireAnimationResource(playbacks[i].mAnimName,
                                                       &bank[slot].mDuration,
                                                       &bank[slot].mAnimation,
                                                       &bank[slot].mAuxiliary);
                if (!bank[slot].mAnimation)
                    found = 0;
                if (!alternate && bank[slot].mDuration == 0.0f) {
                    cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                    if (events.GetCount()) {
                        float time = events.GetEventTime(events.GetCount() - 1);
                        bank[slot].mDuration = (int)(time + 1.0f);
                    }
                }
                bank[slot].mKey = playbacks[i].mAnimName;
            }
            slots[i] = slot;
        }
    }
    return found;
}

// An animation that is not loaded moves on too, as long as its length is known.
void cWarpObject::Advance(cWarpPlayback* playbacks, int count, int flags)
{
    if (!count)
        return;
    Slot* bank = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int slots[8];
    LoadAnimations(flags, playbacks, count, slots);
    for (int i = 0; i < count; ++i) {
        int slot = slots[i];
        float duration = 0.0f;
        if (slot >= 0)
            duration = bank[slot].mDuration;
        else
            duration = mMissing.mDuration;
        playbacks[i].mLastFraction = playbacks[i].mFraction;
        cAnimInfo* info = playbacks[i].mInfo;
        if (duration > 0.0f)
            AdvanceFraction(info, &playbacks[i].mFraction, duration,
                            playbacks[i].mFrameTime);
    }
}

// Nothing in the game's poses moves the player this way.
cSceneObject cWarpObject::GetMovement(float)
{
    cSceneObject movement;
    movement.SetPosition(gZeroCoord3);
    movement.SetAngles(gZeroCoord3);
    return movement;
}

// Animations run at their own rate, 60 frames a second when none is recorded.
void cWarpObject::AdvanceFraction(cAnimInfo* info, float* fraction, float duration, float time)
{
    const cAnimPlaybackSettings* settings = 0;
    if (info)
        settings = info->GetPlayback();
    float frames = duration - 1.0f;
    float frame = *fraction * frames;
    float rate = 0.0f;
    float speed = 1.0f;
    if (settings) {
        rate = settings->mDataRate;
        speed = 1.0f;
    }
    if (rate <= 0.0f)
        rate = 60.0f;
    if (speed <= 0.0f)
        speed = 1.0f;
    float step = time * rate * speed;
    frame += step;
    *fraction = frame / frames;
}

// The result replaces the first pose.
void cWarpObject::BlendPose(float* pose, const float* other, float weight, int mask)
{
    EAGLAnim::FnPoseBlender::Blend(mBoneCount, weight, other, pose, pose, &lbl_80699B14[mask]);
}

// The height goes to the player on its own first, then with the player's own height in its place.
void cWarpObject::ReportHips(float* pose)
{
    COORD3 position;
    GetBonePosition(pose, lbl_80624278->GetHipsNodeIndex(), &position);
    mContext->Unk80256CB4(position.y);
    position.y = mContext->GetModelPosition().y;
    mContext->SetChooserPosition(position);
}

// Asks for the node in the world, from the pose being made.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat)
{
    return GetNode(node, position, rotation, quat, kPlaced | kWorkPose);
}

// The rotation comes as a quaternion if one is asked for, else as a matrix.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat, int flags)
{
    EAGL::Transform transform;
    GetNodeTransform(node, &transform, flags);
    if (!quat) {
        MATRIX3 unusedRotation;
        COORD3 unusedPosition;
        transform.ExtractRotTrans(rotation ? rotation : &unusedRotation,
                                  position ? position : &unusedPosition);
    } else {
        COORD4 translation;
        transform.ExtractQuatTrans(quat, &translation);
        if (position)
            *position = *(COORD3*)&translation;
    }
    return 1;
}

// A player that is mirrored, or left-handed in a right-handed animation, has the x axis turned.
void cWarpObject::GetNodeTransform(int node, EAGL::Transform* transform, int flags)
{
    cChooseContext* context = mContext;
    EAGL::Transform* nodes = EAGLAnimationBuffer;
    int mirrored;
    if (flags & kWorkPose) {
        mSkeleton->PoseSQTToGlobal(mPose, nodes, 0);
        mirrored = context->Unk80256BFC();
    } else {
        mirrored = context->Unk80256C30();
        mSkeleton->PoseSQTToGlobal(mShownPose, nodes, 0);
    }
    if (flags & kPlaced) {
        if (flags & kWorkPose) {
            COORD3 position = gZeroCoord3;
            COORD3 scale = context->GetModelScale();
            if (!lbl_806242A0) {
                position = context->GetModelPosition();
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            } else {
                position = lbl_80695940;
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            }
        } else {
            *transform = *context->GetPoseTransform();
        }
    } else {
        COORD3 scale = context->GetModelScale();
        transform->BuildScale(scale.x, scale.y, scale.z, 1.0f);
    }
    if (mirrored)
        transform->PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
    transform->PreMult(nodes[node]);
}

// Both sets of slots are empty afterwards.
void cWarpObject::ReleaseAll()
{
    for (int i = 0; i < kSlotCount; ++i) {
        if (mSlots[i].mAnimation)
            lbl_80624278->ReleaseAnimationResource(mSlots[i].mKey, mSlots[i].mAnimation,
                                                   mSlots[i].mAuxiliary);
        if (mAlternateSlots[i].mAnimation)
            lbl_80624278->ReleaseAnimationResource(mAlternateSlots[i].mKey,
                                                   mAlternateSlots[i].mAnimation,
                                                   mAlternateSlots[i].mAuxiliary);
        mSlots[i].mKey = 0;
        mSlots[i].mAnimation = 0;
        mSlots[i].mAuxiliary = 0;
        mAlternateSlots[i].mKey = 0;
        mAlternateSlots[i].mAnimation = 0;
        mAlternateSlots[i].mAuxiliary = 0;
    }
}

// Only the height stays, in units of the player's own size if unscale is set.
void cWarpObject::CenterHips(float* pose, int unscale)
{
    COORD3 position;
    int hips = lbl_80624278->GetHipsNodeIndex();
    GetBonePosition(pose, hips, &position);
    position.x = 0.0f;
    position.z = 0.0f;
    if (unscale)
        position.y /= mContext->GetModelScale().y;
    SetBonePosition(pose, hips, position);
}

// The base event supplies no receiver for a position or rotation.
cAnimationTransformEvent* cAnimationEvent::GetTransformEvent()
{
    return 0;
}

// Concrete events can expose their settings for tuning.
void cAnimationEvent::Register()
{
}

// Animation events supply a nonzero value for the inherited tuning hook.
int cAnimationEvent::Slot10()
{
    return 1;
}

// Supplies the class name used by the shared tuning system.
const char* cAnimInfo::GetName()
{
    return GetTypeName();
}

// The registry keys these records by the hash of their class name.
unsigned int cAnimInfo::GetTypeId()
{
    return lbl_8069593C;
}

// Names the playback settings class for registration and lookup.
const char* cAnimInfo::GetTypeName()
{
    return "cAnimInfo";
}

// A base chooser does not make this alternate selection.
int cChooser::ChooserSlot12(cChoice*, cChooseContext*, int)
{
    return 0;
}

// Uses the chooser's own selection test.
int cChooser::ChooserSlot14(cChoice* choice, cChooseContext* context)
{
    return ChooserSlot13(choice, context);
}

// The base chooser has no enumerated animations.
int cChooser::ChooserSlot15()
{
    return 0;
}

// The base chooser cannot supply an animation by index.
cAnimAsset* cChooser::ChooserSlot16(int)
{
    return 0;
}

// Supplies the class ID used by the tuning registry.
unsigned int cConnection::GetTypeId()
{
    return lbl_8069595C;
}

// Supplies the fixed destination for this connection.
unsigned int cConnection::GetDestination(unsigned int, cChooseContext*)
{
    return mDestination;
}

// Checks for a keyed list or a default name.
inline int HasAnimationNames(const cAnimPairList& transitions)
{
    return transitions.mMap || transitions.mDefaultName;
}

// Checks for a keyed list or a default transition name.
int cConnection::HasTransitionNames()
{
    return HasAnimationNames(mTransitions);
}

// Supplies the class ID used by the tuning registry.
unsigned int cConduit::GetTypeId()
{
    return lbl_80695960;
}

// Checks for a keyed list or a default transition name.
int cConduit::HasTransitionNames()
{
    return HasAnimationNames(mTransitions);
}

// Supplies the class ID used by the tuning registry.
unsigned int cTransition::GetTypeId()
{
    return lbl_80695964;
}

// Uses the class hash installed by animation library initialization.
unsigned int cAnimation::GetTypeId()
{
    return lbl_80695968;
}

// Uses the class hash installed by animation library initialization.
unsigned int cState::GetTypeId()
{
    return lbl_80699B0C;
}

// Uses the class hash installed by animation library initialization.
unsigned int cSubContainer::GetTypeId()
{
    return lbl_80699B10;
}
