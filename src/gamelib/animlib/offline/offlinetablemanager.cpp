// One table of tuning records, read from a text file.
int gParsedTypeCount = 0; // how many record types the tables' files had
const char* cTunablesList::sParsePosition;

// Creates a unique-key index for the table's tuning records.
void cTunablesList::Table::AllocateIndex(int capacity)
{
    mEntries = new ((cMemHeap*)0)
        cHashTable(capacity, 0, 0,
                   "C:/mvp2004/libraries/gamelib/source/animlib/offline/offlinetablemanager.cpp", 96);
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

// Reads a tuning file into the table. The file lists its records type by type: the type and its
// member names, then each record's name and the text of its members.
void cTunablesList::Table::Parse(const char* text, int length)
{
    enum { kValueCapacity = 30000 };
    if (text && length) {
        char* value = new ((cMemHeap*)0x100) char[kValueCapacity];
        const char* cursor = text;
        int copied = 0;
        while (text[length - 1] == '\n' || text[length - 1] == '\r')
            --length;
        int remaining = length;
        int mostMembers = 0;
        while ((unsigned int)(cursor - text) < (unsigned int)length) {
            const char* token;
            int tokenLength;
            SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
            unsigned int typeId = ReadHexNumber(token, 0);
            SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
            int memberCount = atoi(token);
            if (memberCount > mostMembers)
                mostMembers = memberCount;
            SplitToken(&cursor, &remaining, ';', &token, &tokenLength);
            int recordCount = atoi(token);
            for (int i = 0; i < memberCount; ++i) {
                SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                int index = atoi(token);
                CopyToken(cursor, length, mNames[index].mName, 50, ';', &copied);
                cursor += copied + 1;
                mNameIndices[i] = index;
            }
            ++gParsedTypeCount;
            for (int i = 0; i < recordCount; ++i) {
                bool known = true;
                SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                unsigned int nameHash = ReadHexNumber(token, 0);
                cTunables* record = FindOrCreateTuningRecord(typeId, nameHash, this);
                if (!record)
                    known = false;
                if (known && i == 0) {
                    for (int j = 0; j < memberCount; ++j) {
                        int index = mNameIndices[j];
                        mNames[index].mMemberIndex =
                            FindTuningMemberIndex(typeId, mNames[index].mName);
                    }
                }
                if (known) {
                    if (Find(typeId, nameHash))
                        mEntries->ReplaceValues((int)record, typeId, nameHash);
                    else
                        mEntries->AppendUnsorted((int)record, typeId, nameHash);
                }
                sParsePosition = cursor;
                SplitToken(&cursor, &remaining, ';', &token, &tokenLength);
                int valueCount = atoi(token);
                for (int j = 0; j < valueCount; ++j) {
                    SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                    int index = atoi(token);
                    CopyToken(cursor, length, value, kValueCapacity, ';', &copied);
                    cursor += copied + 1;
                    if (known)
                        SetTuningMember(typeId, mNames[index].mMemberIndex, value);
                }
                if (known)
                    FinishTuningRecord(typeId, nameHash, 1, record);
            }
        }
        mEntries->SortEntries();
        delete value; // Not delete[], though it is an array.
    }
}

// Looks up a named record after verifying that the requested class is registered.
cTunables* cTunablesList::Table::Find(unsigned int typeId, unsigned int nameHash)
{
    const unsigned int typeCapacity = cTunables::kMaxTypes;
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
