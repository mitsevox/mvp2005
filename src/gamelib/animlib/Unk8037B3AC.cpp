#include "gamelib/tunables.h"
#include "gamelib/gamelib.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/animgraph.h"
#include "gamelib/animlib/tuningtable.h"
#include "gamelib/animlib/warpslots.h"
#include "common/animation/animationevent.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "string.h"

extern "C" {
unsigned int fn_80384C88(char* text, int size, cHashTable** map, int keyedPairs,
                         const char* listType, const char* defaultToken);
extern const char* lbl_806242C0;
extern unsigned int lbl_8069593C;
}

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

int LookupTuningType(unsigned int typeId);
void ClearTuningRegistrations();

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

// Sets the per-record workspace capacity before loading any tables.
void ConfigureTuningMemberCapacity(int capacity)
{
    lbl_80624288 = capacity;
    AllocateTuningMembers(capacity);
}

// Clears registered pointers while preserving the number of assigned slots.
void ClearTuningRegistrationSlots()
{
    for (int index = 0; index < lbl_80624250; ++index)
        lbl_806E9684[index] = 0;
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

// Discards the second override and prepares a fresh table at the same capacity.
void cTunablesList::ResetSecondary()
{
    if (mSecondary)
        delete mSecondary;
    mSecondary = 0;
    ReplaceTable(mSecondary, lbl_80624294);
}

// Closes the backing archive when the list holds a handle.
void cTunablesList::CloseArchive()
{
    if (mArchive)
        FILESYS_delbigsync(mArchive, 100);
}

// Opens an archive only when the tuning file provider can find it.
void cTunablesList::OpenArchive(const char* name)
{
    mArchive = 0;
    if (lbl_8062426C->FileExists(name)) {
        FILESYS_addbigsync(name, 0, 0, &mArchive);
    }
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

// Clears the three tables that can override the default records.
void cTunablesList::ClearOverrides()
{
    ClearFallback();
    ClearPrimary();
    ClearSecondary();
}

extern const char lbl_80605830[];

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
    int value = 0;
    if (mPrimary)
        value = mPrimary->FindValue(nameHash);

    if ((value == -1 || value == 0) && mSecondary) {
        value = mSecondary->FindValue(nameHash);
    }

    if ((value == -1 || value == 0) && mFallback) {
        value = mFallback->FindValue(nameHash);
    }

    if ((value == -1 || value == 0) && mDefault) {
        value = mDefault->FindValue(nameHash);
    }
    return value;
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

// Transforms all four components through the staged point operation.
void cSceneObject::TransformLocalPoint(const COORD4* input, COORD4* output)
{
    if (!mMatrixValid)
        fn_8037D768(this);
    COORD4 point = *input;
    COORD4 result = *output;
    mTransform.TransformPoint(point, result);
    *output = result;
}

// Applies the placement matrix's three-component point operation.
void cSceneObject::TransformLocalPoint(const COORD3* input, COORD3* output)
{
    if (!mMatrixValid)
        fn_8037D768(this);
    mTransform.TransformPoint(*input, *output);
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

// Exposes an RGB triplet stored as normalized floats.
void cTunables::AddColor(const char* name, COORD3* color)
{
    AddMember(0x12, 0, name, color, 0, 0, 0);
}

// Preserves a three-integer setting as one entry in the tuning text.
void cTunables::AddIntTriple(const char* name, int* values)
{
    AddMember(14, 0, name, values, 0, 0, 0);
}

// Leaves text conversion to the registered value's parser.
void cTunables::AddParsable(const char* kind, const char* name, cParsable* value, const char* format)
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

// The base event supplies no receiver for a position or rotation.
cAnimationTransformEvent* cAnimationEvent::GetTransformEvent()
{
    return 0;
}

// Sends the event's code and record to the playback target and optional listener.
void cAnimationEvent::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    fn_8037893C(target, GetEventType(), this, 1, listener);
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

// The short form selects with the two optional inputs cleared.
int cChooser::Choose(cChoice* choice, cChooseContext* context, int b, int c)
{
    return Choose(choice, context, 0, b, c, 0);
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

// Starts without a default name, resolved animation or keyed entries.
cAnimPairList::cAnimPairList()
{
    mMap = 0;
    mDefaultName = 0;
    mDefault = 0;
}

extern const char lbl_80605CEC[];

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
    mDefaultName = fn_80384C88(const_cast<char*>(text), size, &mMap, 1, "cPathList", lbl_806242C0);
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

// Copies this key's record pointers up to the supplied capacity, if nonzero.
int cAnimPairList::Collect(unsigned int key, cTunables** records, int capacity)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (capacity && count > capacity)
            count = capacity;
        if (count > 0) {
            int remaining = count;
            do {
                int name, record;
                mMap->GetValues(name, record, index);
                *records++ = (cTunables*)record;
                ++index;
            } while (--remaining);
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

// Registers the record and starts with no event markers.
cAnimInfo::cAnimInfo()
    : cTunables(lbl_8069593C)
{
}

// The event list releases its markers before the tuning record goes away.
cAnimInfo::~cAnimInfo()
{
}

extern const float lbl_806059CC;
extern const char lbl_806059D0[], lbl_806059D8[], lbl_806059E0[], lbl_806059E8[];
extern const char lbl_806059EC[], lbl_806059F0[], lbl_806059FC[];
extern const char lbl_80605A04[], lbl_80605A0C[];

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

// Resets playback values without disturbing the event list.
void cAnimInfo::Slot6()
{
    mPlayback.Reset();
}

// Supplies the class name used by the shared tuning system.
const char* cAnimInfo::GetName()
{
    return GetTypeName();
}

// Names the playback settings class for registration and lookup.
const char* cAnimInfo::GetTypeName()
{
    return "cAnimInfo";
}

// The registry keys these records by the hash of their class name.
unsigned int cAnimInfo::GetTypeId()
{
    return lbl_8069593C;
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

// Supplies the heading in radians for comparing animation directions.
float cPlayerNode618::GetHeading()
{
    return mHeading;
}

// Updates the heading used by animation selection.
void cPlayerNode618::SetHeading(float heading)
{
    mHeading = heading;
}

// A zero input leaves the current animation selection code in place.
void cPlayerNode618::SetAnimationCode(int code)
{
    if (code) {
        mAnimationCode = code;
    }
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

extern unsigned int lbl_8069595C, lbl_80695960, lbl_80695964;
extern unsigned int lbl_806242B0, lbl_806242B4, lbl_806242B8;
extern const char lbl_80605A18[], lbl_80605A24[], lbl_80605A30[];
extern const char lbl_80605BB0[], lbl_80605BB8[], lbl_80605BBC[], lbl_80605BCC[];
extern const char lbl_80605BD0[], lbl_80605BDC[], lbl_80605BE8[], lbl_80605BF0[];
extern const char lbl_80605C00[], lbl_80605C0C[], lbl_80605C14[], lbl_80605C24[];
extern const char lbl_80605C30[], lbl_80605C44[];
extern const float lbl_80605BFC;
static inline int HasAnimationNames(const cAnimPairList& transitions)
{
    return transitions.mMap || transitions.mDefaultName;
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

// Invalidates the resolved transitions so they can be read again.
void cConnection::Slot8()
{
    mTransitionsResolved = 0;
}

// Finds a registered connection by its name hash.
cConnection* cConnection::Find(unsigned int name)
{
    return (cConnection*) cTunablesList::Get()->Find(lbl_8069595C, name, 0);
}

// Resolves and inspects the connection's blend metadata only on first use.
void cConnection::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(lbl_80605A30);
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

// Finds the first transition name registered for this key.
unsigned int cConnection::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConnection::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Resolves transition names before checking for an explicit blend start.
int cConnection::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Supplies the name used by the tuning registry.
const char* cConnection::GetName()
{
    return GetTypeName();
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

// Checks for a keyed list or a default transition name.
int cConnection::HasTransitionNames()
{
    return HasAnimationNames(mTransitions);
}

// Names the record type for lookup.
const char* cConnection::GetTypeName()
{
    return lbl_80605A18;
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

// Invalidates the resolved transitions so they can be read again.
void cConduit::Slot8()
{
    mTransitionsResolved = 0;
}

// Resolves and inspects the conduit blend metadata only on first use.
void cConduit::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(lbl_80605A30);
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

// Finds the first transition name registered for this key.
unsigned int cConduit::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConduit::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Resolves transition names before checking for an explicit blend start.
int cConduit::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Supplies the name used by the tuning registry.
const char* cConduit::GetName()
{
    return GetTypeName();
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

// Names the record type for lookup.
const char* cConduit::GetTypeName()
{
    return lbl_80605A24;
}

// Starts with no transition markers and zero blend timing.
cTransition::cTransition() : cTunables(lbl_80695964)
{
    mBlendDuration = lbl_80605BFC;
    mFromEvent = 0;
    mToOffset = lbl_80605BFC;
    mBlendFunction = 0;
    mBlendStart = 0;
    mToEvent = 0;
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

// Supplies the name used by the tuning registry.
const char* cTransition::GetName()
{
    return GetTypeName();
}

// Supplies the class ID used by the tuning registry.
unsigned int cTransition::GetTypeId()
{
    return lbl_80695964;
}

// Names the record type for lookup.
const char* cTransition::GetTypeName()
{
    return lbl_80605A30;
}

extern unsigned int lbl_80695968, lbl_80699B0C, lbl_80699B10;
extern const char lbl_80605A3C[], lbl_80605A48[], lbl_80605A50[];
extern const char lbl_80605C50[], lbl_80605C5C[], lbl_80605C6C[], lbl_80605C7C[];

// Registers the two animation identifiers and its keyed connection list.
void cAnimation::Register()
{
    AddHash(lbl_80605C50, &mAnimName);
    AddHash(lbl_80605C5C, &mAnimFullName);
    AddParsable(lbl_80605C6C, lbl_80605C7C, &mConnections, 0);
}

// Exposes the animation class name to the tuning registry.
const char* cAnimation::GetName()
{
    return GetTypeName();
}

// Uses the class hash installed by animation library initialization.
unsigned int cAnimation::GetTypeId()
{
    return lbl_80695968;
}

// Text key for individual animation records.
const char* cAnimation::GetTypeName()
{
    return lbl_80605A3C;
}

extern const char lbl_806059E8[], lbl_806059EC[];
extern const char lbl_80605CAC[], lbl_80605CB8[], lbl_80605CBC[];
extern const char lbl_80605CC8[], lbl_80605CD4[], lbl_80605CE0[];
extern const char* lbl_80624284;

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

// The registry creates graph states on the main heap.
cTunables* cState::Create()
{
    return new (gMainHeap) cState;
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

// Exposes the state class name to the tuning registry.
const char* cState::GetName()
{
    return GetTypeName();
}

// Uses the class hash installed by animation library initialization.
unsigned int cState::GetTypeId()
{
    return lbl_80699B0C;
}

// Text key for animation states.
const char* cState::GetTypeName()
{
    return lbl_80605A48;
}

// Looks up an animation state by its record-name hash.
cState* cState::Find(unsigned int nameHash)
{
    return (cState*)cTunablesList::Get()->Find(lbl_80699B0C, nameHash, 0);
}

// A subcontainer resolves its chooser list on first use.
cSubContainer::cSubContainer() : cAnimAsset(lbl_80699B10), mChooserList(0)
{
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

// Exposes the chooser-list name used when the subcontainer is first opened.
void cSubContainer::Register()
{
    AddHash(lbl_80605BF0, &mChooserListName);
}

// Exposes the subcontainer class name to the tuning registry.
const char* cSubContainer::GetName()
{
    return GetTypeName();
}

// Uses the class hash installed by animation library initialization.
unsigned int cSubContainer::GetTypeId()
{
    return lbl_80699B10;
}

// Text key for animation subcontainers.
const char* cSubContainer::GetTypeName()
{
    return lbl_80605A50;
}

// The registry creates animation records on the main heap.
cTunables* cAnimation::Create()
{
    return new (gMainHeap) cAnimation;
}

// Invalidates cached connection resolution.
void cAnimation::Slot8()
{
    mConnectionFlags &= ~0x20000U;
}

// Resolves the connection keys and binds the animation metadata on demand.
void cAnimation::ResolveConnections()
{
    if (!(mConnectionFlags & 0x20000U)) {
        cAnimPairList& connections = mConnections;
        connections.Resolve(lbl_80605A18);
        mConnectionFlags |= 0x20000U;
        mAnimInfo = cAnimInfo::Find(mAnimFullName);
        cHashTable* map = connections.mMap;
        if (map) {
            cAnimationRegistryMapper mapper;
            map->RemapHashes(mapper);
        }
    }
}

// Resolves connection names before looking for a keyed edge.
cConnection* cAnimation::FindConnection(unsigned int key)
{
    ResolveConnections();
    return (cConnection*)mConnections.Get(key, 0);
}

// The registry creates subcontainer records on the main heap.
cTunables* cSubContainer::Create()
{
    return new (gMainHeap) cSubContainer;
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
