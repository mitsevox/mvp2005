// The game's list of tuning records: the tables that are loaded, and the search through them.
cTunablesList* gTunablesList = 0;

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
    delete gTunablesList;
    gTunablesList = 0;
}

// Initializes the tuning list and its member workspace on first access.
cTunablesList* cTunablesList::Get()
{
    if (!gTunablesList) {
        gTunablesList = new ((cMemHeap*)0) cTunablesList;
        gTunablesList->OpenArchive("datafile/datafile.big");
        int membersAllocated = gTuningMembers ? 1 : 0;
        if (!membersAllocated) {
            AllocateTuningMembers(gTuningMemberCapacity);
        }
    }
    return gTunablesList;
}

// Opens an archive only when the tuning file provider can find it.
void cTunablesList::OpenArchive(const char* name)
{
    mArchive = 0;
    if (gTuningArchiveAccess->FileExists(name)) {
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
    int status = LoadTable("datafile.txt", mDefault, gDefaultTableCapacity);
    if (status) {
        status = LoadTable("igflow.txt", mDefault, gCompanionTableCapacity);
    }
    return status;
}

// Loads the fallback table once, using its separate allocation heap.
int cTunablesList::LoadFallback()
{
    int status = 0;
    if (!mFallback) {
        cMemHeap* previousHeap = cMemHeap::sMain;
        cMemHeap::sMain = gMenuHeap;
        status = LoadTable("feflow.txt", mFallback, gFallbackTableCapacity);
        cMemHeap::sMain = previousHeap;
    }
    return status;
}

// Loads records into the first override table, using its own capacity.
int cTunablesList::LoadPrimary(const char* name)
{
    return LoadTable(name, mPrimary, gPrimaryTableCapacity);
}

// Loads records into the second override table, using its own capacity.
int cTunablesList::LoadSecondary(const char* name)
{
    return LoadTable(name, mSecondary, gSecondaryTableCapacity);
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
    char* source = gTuningArchiveAccess->ReadFile(path, 0x100, &size);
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
    table = new ((cMemHeap*)0) Table(capacity, gTuningMemberCapacity);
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
    ReplaceTable(mSecondary, gSecondaryTableCapacity);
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
