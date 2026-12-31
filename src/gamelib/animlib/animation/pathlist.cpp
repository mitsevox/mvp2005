// Lists of animations by key, read from text.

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
            *map = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100))
                cHashTable(count, (cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100), 1,
                           "C:/mvp2004/libraries/gamelib/source/animlib/animation/pathlist.cpp", 100);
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
        mMap = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100))
            cHashTable(*input.mMap, (cMemHeap*)0x100,
                       "C:/mvp2004/libraries/gamelib/source/animlib/animation/pathlist.cpp", 170);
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

const char* gPairListDefaultToken = "*";

// Reads the keyed paths and retains the default by name until resolution.
void cAnimPairList::Parse(const char* text, int size)
{
    mDefaultName = ParsePairs(const_cast<char*>(text), size, &mMap, 1, "cPathList", gPairListDefaultToken);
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
