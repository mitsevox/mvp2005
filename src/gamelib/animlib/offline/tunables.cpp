// The tuning records: what a record registers about its members, and how a value is read from text.

// Called after a block that the core library takes straight from a heap. A block for a heap that has a
// slot in the registry comes without the call.
void (*gAllocationHook)() = 0;
const char* gUnusedTunablesText = " #@ "; // nothing reads it

// The types of tuning record, and the settings of the one that is being registered.
int gTuningTypeCount = 0;
cTuningMemberRegistration* gTuningMembers = 0;
int gRegisteringTuningMembers = 0;
int gTuningTypeCacheStale = 1;

cTunables* cTunables::sTypes[kMaxTypes];
int cTunables::sMemberCount;
unsigned int cTunables::sMembersType;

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
    AddMember(kTuningBool, 0, name, value, range, def, 0);
}

// Exposes an integer value with its range and default text.
void cTunables::AddInt(const char* name, int* value, const char* range, const char* def)
{
    AddMember(kTuningInt, 0, name, value, range, def, 0);
}

// Keeps small integer settings in their existing byte fields.
void cTunables::AddByte(const char* name, char* value, const char* range, const char* def)
{
    AddMember(kTuningByte, 0, name, value, range, def, 0);
}

// Exposes a floating-point value with its range and default text.
void cTunables::AddFloat(const char* name, float* value, const char* range, const char* def)
{
    AddMember(kTuningFloat, 0, name, value, range, def, 0);
}

// Adds a line of explanatory text without binding a value.
void cTunables::AddLabel(const char* name, const char* text)
{
    AddMember(kTuningLabel, 0, name, 0, 0, text, 0);
}

// Registers text and, when provided, the destination buffer's limit.
void cTunables::AddString(const char* name, char* value, int maxLength, const char* text)
{
    AddMember(kTuningString, 0, name, value, text, 0, maxLength);
}

// A named reference accepts records from the supplied types.
void cTunables::AddHash(const char* name, unsigned int* value, const char* typeNames)
{
    AddMember(kTuningReference, 0, name, value, typeNames, 0, 0);
}

// A name stored as a hash needs no list of type choices.
void cTunables::AddHash(const char* name, unsigned int* value)
{
    AddMember(kTuningHash, 0, name, value, 0, 0, 0);
}

// The stored value is the selected name's hash.
void cTunables::AddHashEnum(const char* name, unsigned int* value, const char* choices)
{
    AddMember(kTuningHashEnum, 0, name, value, choices, 0, 0);
}

// Registers an ordinal selection using the four-argument format.
void cTunables::AddEnum(const char* name, int* value, const char* choices, const char* extra)
{
    AddMember(kTuningNamedEnum, 0, name, value, choices, extra, 0);
}

// Stores the chosen item's position in the choice list.
void cTunables::AddEnum(const char* name, int* value, const char* choices)
{
    AddMember(kTuningEnum, 0, name, value, choices, 0, 0);
}

// Preserves a three-integer setting as one entry in the tuning text.
void cTunables::AddIntTriple(const char* name, int* values)
{
    AddMember(kTuningIntTriple, 0, name, values, 0, 0, 0);
}

// Leaves text conversion to the registered value's parser.
void cTunables::AddParsable(const char* kind, const char* name, cParsable* value,
                            const char* format)
{
    AddMember(kTuningParsable, kind, name, value, format, 0, 0);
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
    AddMember(kTuningColor, 0, name, color, 0, 0, 0);
}

// Reserves descriptors for the largest tuning record loaded this session.
void AllocateTuningMembers(int capacity)
{
    gTuningMembers = new ((cMemHeap*)0) cTuningMemberRegistration[capacity];
}

// Releases the reusable member descriptors at tuning shutdown.
void FreeTuningMembers()
{
    if (gTuningMembers) {
        delete[] gTuningMembers;
        gTuningMembers = 0;
    }
}

// Registers a type name once, leaving existing registration slots in place.
void RegisterTuningType(cTunables* record, const char* name)
{
    if (!gTuningTypeCount) {
        for (int i = 0; i < cTunables::kMaxTypes; ++i) {
            cTunables::sTypes[i] = 0;
            cTunables::sMemberCount = 0;
        }
    }
    if (gTuningTypeCount < cTunables::kMaxTypes && LookupTuningType(HashString(name, 0)) == -1) {
        cTunables::sTypes[gTuningTypeCount] = record;
        ++gTuningTypeCount;
    }
}

// Registers a type when the caller already has its class hash.
void RegisterTuningType(cTunables* record, unsigned int typeId)
{
    if (!gTuningTypeCount) {
        for (int i = 0; i < cTunables::kMaxTypes; ++i) {
            cTunables::sTypes[i] = 0;
            cTunables::sMemberCount = 0;
        }
    }
    if (gTuningTypeCount < cTunables::kMaxTypes && LookupTuningType(typeId) == -1) {
        cTunables::sTypes[gTuningTypeCount] = record;
        ++gTuningTypeCount;
    }
}

// Refreshes the descriptor workspace when the selected record type changes.
int PrepareTuningMembers(unsigned int typeId)
{
    if (cTunables::sMembersType != typeId) {
        int slot = LookupTuningType(typeId);
        if (slot == -1) {
            return 0;
        }
        cTunables::sMembersType = typeId;
        cTunables* record = cTunables::sTypes[slot];
        cTunables::sMemberCount = 0;
        gRegisteringTuningMembers = 1;
        record->Register();
        gRegisteringTuningMembers = 0;
    }
    return 1;
}

// Writes a comma-separated list of the registered types that expose a selection name.
void ListSelectableTuningTypes(char* destination, int* remaining)
{
    int first = 1;
    for (int index = 0; index < gTuningTypeCount; ++index) {
        if (cTunables::sTypes[index]->IsSelectable()) {
            if (!first) {
                *destination++ = ',';
                --*remaining;
            } else {
                first = 0;
            }
            int length = strlen(cTunables::sTypes[index]->GetName());
            strncpy(destination, cTunables::sTypes[index]->GetName(), length);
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
    gTuningMembers[cTunables::sMemberCount].mType = type;
    strncpy(gTuningMembers[cTunables::sMemberCount].mName, name, sizeof(gTuningMembers[cTunables::sMemberCount].mName) - 1);
    gTuningMembers[cTunables::sMemberCount].mName[sizeof(gTuningMembers[cTunables::sMemberCount].mName) - 1] = '\0';
    gTuningMembers[cTunables::sMemberCount].mValue = value;
    gTuningMembers[cTunables::sMemberCount].mOptions = options;
    gTuningMembers[cTunables::sMemberCount].mLength = length;
    ++cTunables::sMemberCount;
}

// Starts a group in the registration workspace without binding a value.
void RecordTuningGroupStart(const char*, const char* group)
{
    gTuningMembers[cTunables::sMemberCount].mType = kTuningGroupStart;
    strcpy(gTuningMembers[cTunables::sMemberCount].mName, group);
    gTuningMembers[cTunables::sMemberCount].mValue = 0;
    gTuningMembers[cTunables::sMemberCount].mOptions = 0;
    gTuningMembers[cTunables::sMemberCount].mLength = 0;
    ++cTunables::sMemberCount;
}

// Marks the end of a named group in the registration workspace.
void RecordTuningGroupEnd(const char*, const char* group)
{
    gTuningMembers[cTunables::sMemberCount].mType = kTuningGroupEnd;
    strcpy(gTuningMembers[cTunables::sMemberCount].mName, group);
    gTuningMembers[cTunables::sMemberCount].mValue = 0;
    gTuningMembers[cTunables::sMemberCount].mOptions = 0;
    gTuningMembers[cTunables::sMemberCount].mLength = 0;
    ++cTunables::sMemberCount;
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
            if (cTunables::sTypes[registered]) {
                cTunables::sTypes[registered]->ResetValues();
            }
            cTunables* current = table->Find(typeId, nameHash);
            if (current) {
                result = current;
                found = 1;
            }
        }
        while (!found && index != gTuningTypeCount) {
            cTunables* record = cTunables::sTypes[index];
            if (record && typeId == record->GetTypeId()) {
                found = 1;
                result = cTunables::sTypes[index]->Create();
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
        while (!found && index != cTunables::sMemberCount) {
            if (strcmp(gTuningMembers[index].mName, name) == 0) {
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
    for (int index = 0; index < gTuningTypeCount; ++index)
        cTunables::sTypes[index] = 0;
}

// Sets one member of the type's record from its text in a tuning file, read the way the member was
// registered. The value goes to the registered record; FinishTuningRecord copies it from there.
void SetTuningMember(unsigned int typeId, int index, const char* text)
{
    if (PrepareTuningMembers(typeId) && index >= 0) {
        void* value = gTuningMembers[index].mValue;
        if (value) {
            switch (gTuningMembers[index].mType) {
            case kTuningInt:
            case kTuningEnum:
                *(int*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningByte:
            case kTuningByteEnum:
                *(char*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningShort:
                *(short*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningBool:
                *(bool*)gTuningMembers[index].mValue = atoi(text) ? true : false;
                break;
            case kTuningFloat:
                *(float*)gTuningMembers[index].mValue = atof(text);
                break;
            case kTuningString: {
                char* string = (char*)value;
                int length = gTuningMembers[index].mLength;
                if (length) {
                    --length;
                    strncpy(string, text, length);
                    string[length] = '\0';
                } else {
                    strcpy(string, text);
                }
                break;
            }
            case kTuningHash:
            case kTuningHashEnum:
            case kTuningReference:
                *(unsigned int*)gTuningMembers[index].mValue = HashString(text, 0);
                break;
            case kTuningNamedEnum: {
                const char* choices = gTuningMembers[index].mOptions;
                int choice = 0;
                int length = strlen(text);
                for (;;) {
                    int choiceLength = GetTokenLength(choices, ',');
                    if (!choiceLength) {
                        choice = 0;
                        break;
                    }
                    if (choiceLength == length && strncmp(choices, text, choiceLength) == 0)
                        break;
                    // FAKEMATCH: never true; for the registers of choices and choiceLength.
                    if (choice * 2 & 1) {
                        choices += *choices;
                    }
                    ++choice;
                    choices += choiceLength + 1;
                }
                *(int*)gTuningMembers[index].mValue = choice;
                break;
            }
            case kTuningParsable:
                ((cParsable*)value)->Parse(text, strlen(text));
                break;
            case kTuningIntTriple: {
                int first = 0;
                int second = 0;
                int third = 0;
                sscanf(text, "%d %d %d", &first, &second, &third);
                ((int*)gTuningMembers[index].mValue)[0] = first;
                ((int*)gTuningMembers[index].mValue)[1] = second;
                ((int*)gTuningMembers[index].mValue)[2] = third;
                break;
            }
            case kTuningColor: {
                float scale = 1.0f / 255.0f;
                int red = 0;
                int green = 0;
                int blue = 0;
                sscanf(text, "%d %d %d", &red, &green, &blue);
                ((float*)gTuningMembers[index].mValue)[0] = red * scale;
                ((float*)gTuningMembers[index].mValue)[1] = green * scale;
                ((float*)gTuningMembers[index].mValue)[2] = blue * scale;
                break;
            }
            case kTuningBit: {
                int set = atoi(text);
                int mask = atoi(gTuningMembers[index].mOptions);
                if (set > 0)
                    *(int*)gTuningMembers[index].mValue |= mask;
                else // Clears the whole word: the mask is negated with ! and not with ~.
                    *(int*)gTuningMembers[index].mValue &= !mask;
                break;
            }
            }
        }
    }
}

// Ends the reading of a record: the registered record, which has the values now, converts them, and
// the named record becomes a copy of it. The new contents of the registered record come from a fresh
// one, so that what the two own is not shared.
void FinishTuningRecord(unsigned int typeId, unsigned int nameHash, int loaded, cTunables* record)
{
    int slot = LookupTuningType(typeId);
    if (slot != -1) {
        if (cTunables::sTypes[slot])
            cTunables::sTypes[slot]->OnLoaded(nameHash);
        if (!record)
            record = cTunablesList::Get()->Find(typeId, nameHash, 0);
        if (record && cTunables::sTypes[slot]) {
            if (!loaded)
                record->CopyOwnedDataTo(cTunables::sTypes[slot]);
            record->~cTunables();
            int size = MEM_size(record);
            MEM_copy(record, cTunables::sTypes[slot], size);
            cTunables* fresh = cTunables::sTypes[slot]->Create();
            MEM_copy(cTunables::sTypes[slot], fresh, size);
            MEM_free(fresh);
            record->OnValuesReplaced();
        }
    }
}

// Finds the registration slot by asking each occupied record for its class ID.
int FindRegisteredTuningType(unsigned int typeId)
{
    for (int index = 0; index < gTuningTypeCount; ++index) {
        cTunables* record = cTunables::sTypes[index];
        if (record && typeId == record->GetTypeId()) {
            return index;
        }
    }
    return -1;
}

// Caches registry lookups, using the secondary slots when the first bucket is occupied.
int LookupTuningType(unsigned int typeId)
{
    static int indices[512];
    static unsigned int hashes[512];
    unsigned int bucket = (typeId + ((int)typeId >> 15)) & 0xff;
    if (gTuningTypeCacheStale) {
        gTuningTypeCacheStale = 0;
        for (int i = 0; i < 512; ++i) {
            indices[i] = -1;
        }
    }
    int index = indices[bucket];
    if (index == -1) {
        index = FindRegisteredTuningType(typeId);
        if (index == -1) {
            return -1;
        }
        indices[bucket] = index;
        hashes[bucket] = typeId;
        return index;
    }
    if (hashes[bucket] == typeId) {
        return index;
    }
    for (int i = 255; i < 512; ++i) {
        if (hashes[i] == typeId) {
            return indices[i];
        }
        if (indices[i] == -1) {
            index = FindRegisteredTuningType(typeId);
            if (index != -1) {
                hashes[i] = typeId;
                indices[i] = index;
            }
            return index;
        }
    }
    return -1;
}
