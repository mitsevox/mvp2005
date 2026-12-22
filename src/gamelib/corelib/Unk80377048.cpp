// Allocation, string and quaternion helpers from the core library text span.
#include "common/ai/player/player.h"
#include "common/animation/sceneobject.h"
#include "common/animation/chooser.h"
#include "common/database/databaseindex.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/corelib/heapregistry.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gamelib/corelib/ownedarraystorage.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "math.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

void* MemoryXAlloc(void* context, const char* name, unsigned int size, cMemHeap* heap);
void FreeHeapBlock(void* block);

// New objects without an explicit heap use the library's default heap.
void* operator new(unsigned int size)
{
    return MemoryXAlloc(0, 0, size, 0);
}

// Object storage can return either to a heap pool or to the backing allocator.
void operator delete(void* block)
{
    FreeHeapBlock(block);
}

// Allocates an object using the caller's heap selection.
void* operator new(unsigned int size, cMemHeap* heap)
{
    return MemoryXAlloc(0, 0, size, heap);
}

// Arrays without an explicit heap also use the library's default heap.
void* operator new[](unsigned int size)
{
    return MemoryXAlloc(0, 0, size, 0);
}

// Returns array storage to the heap allocator after its elements are destroyed.
void operator delete[](void* block)
{
    FreeHeapBlock(block);
}

// Allocates contiguous array storage using the caller's heap selection.
void* operator new[](unsigned int size, cMemHeap* heap)
{
    return MemoryXAlloc(0, 0, size, heap);
}

extern cHeapRegistry* lbl_8062421C;
extern int (*lbl_80624220)(const char*);
extern char lbl_80693E8C[1024];

// Returns the active pool registry. A null pointer means pool routing is disabled.
cHeapRegistry* GetHeapRegistry()
{
    return lbl_8062421C;
}

// Resolves a registry slot to its small-allocation pool when pooling is active.
cAllocationPool* cHeapRegistry::GetPool(int index)
{
    if (!mPoolState || index == -1) {
        return 0;
    }
    int key = GetKey(index);
    return mTable->Get(key)->mPool;
}

// Gets the table key associated with a registry slot.
int cHeapRegistry::GetKey(int index)
{
    return mKeys[index];
}

// Finds the first slot that holds the requested table key.
int cHeapRegistry::FindSlot(int key)
{
    unsigned int count = mTable->GetCount();
    for (unsigned int index = 0; index < count; ++index) {
        if (mKeys[index] == key) {
            return index;
        }
    }
    return -1;
}

// Resolves a registry slot to the allocator's memory class selector.
cMemHeap* cHeapRegistry::GetHeap(int index)
{
    int key = GetKey(index);
    return mTable->Get(key)->mHeap;
}

// Finds a registered slot for the supplied memory class selector.
int cHeapRegistry::FindHeapSlot(cMemHeap* heap)
{
    unsigned int count = mTable->GetHeapCount();
    for (unsigned int key = 0; key < count; ++key) {
        int slot = FindSlot(key);
        if (slot != -1 && GetHeap(slot) == heap) {
            return slot;
        }
    }
    return -1;
}

// This pool configuration uses the same maximum block size for every slot.
unsigned int cHeapRegistry::GetPoolLimit(int)
{
    return 0x2300;
}

// Stores the location supplied for this choice.
void cAnimationState::SetPosition(const COORD3& position)
{
    mTransform.m.m44[3][0] = position.x;
    mTransform.m.m44[3][1] = position.y;
    mTransform.m.m44[3][2] = position.z;
}

// Returns a three-component copy of the location.
COORD3 cAnimationState::GetPosition()
{
    COORD3 position;
    position.x = mTransform.m.m44[3][0];
    position.y = mTransform.m.m44[3][1];
    position.z = mTransform.m.m44[3][2];
    return position;
}

extern const float lbl_80605708;

// Rebuilds the three basis vectors for this heading in radians.
void cAnimationState::SetHeading(float heading)
{
    float sine = sinf(heading);
    float cosine = cosf(heading);
    mTransform.m.m44[0][0] = cosine;
    mTransform.m.m44[0][1] = 0.0f;
    mTransform.m.m44[0][2] = -sine;
    mTransform.m.m44[1][0] = 0.0f;
    mTransform.m.m44[1][1] = lbl_80605708;
    mTransform.m.m44[1][2] = 0.0f;
    mTransform.m.m44[2][0] = sine;
    mTransform.m.m44[2][1] = 0.0f;
    mTransform.m.m44[2][2] = cosine;
}

// Reads the heading in radians from the first axis.
float cAnimationState::GetHeading()
{
    float heading = -atan2f(mTransform.m.m44[0][2], mTransform.m.m44[0][0]);
    return heading;
}

// The default diagnostic destination is standard output.
int PrintDiagnostic(const char* text)
{
    return printf(text);
}

// Formats a diagnostic for the active destination. A null format clears the message.
int ReportDiagnostic(const char* format, ...)
{
    if (format) {
        va_list args;
        va_start(args, format);
        vsprintf(lbl_80693E8C, format, args);
        va_end(args);
    } else {
        lbl_80693E8C[0] = '\0';
    }
    if (lbl_80624220) {
        lbl_80624220(lbl_80693E8C);
    }
    return 0;
}

// Releases the backing entries allocated for this table.
cHashTable::~cHashTable()
{
    delete[] mEntries;
}

// Finds the first matching hash and the number of entries sharing it.
// On a miss, supplies the slot where that hash can be inserted.
int cHashTable::Search(unsigned int hash, int& index)
{
    int first = 0;
    int last = mCount - 1;
    index = 0;
    while (last >= first) {
        index = (last + first + 1) >> 1;
        if ((int)hash == mEntries[index].mHash) {
            if (mAllowDuplicates) {
                const Entry* entries = mEntries;
                int count = 1;
                int after = index + 1;
                // port: The duplicate probes can read one entry past either bound.
                while ((int)hash == entries[after].mHash && after <= last) {
                    ++count;
                    ++after;
                }
                int before = index - 1;
                while ((int)hash == entries[before].mHash && before >= first) {
                    ++count;
                    --before;
                }
                index = before + 1;
                return count;
            }
            return 1;
        }
        if ((int)hash > mEntries[index].mHash) {
            first = index + 1;
        } else {
            last = index - 1;
        }
    }
    index = (last + first + 1) >> 1;
    return 0;
}

extern unsigned int lbl_80624224;

// Preserves signed-hash ordering when adding a key. Duplicates append to their run.
int cHashTable::InsertHash(unsigned int hash)
{
    int index;
    int count = Search(hash, index);
    if (!count || mAllowDuplicates) {
        index += count;
        for (int entry = mCount - 1; entry >= index; --entry) {
            mEntries[entry + 1] = mEntries[entry];
            ++lbl_80624224;
        }
        mEntries[index].mHash = hash;
        ++mCount;
    }
    return index;
}

// Compacts the sorted entries after a deletion.
void cHashTable::RemoveAt(int index)
{
    for (int entry = index; entry < mCount - 1; ++entry) {
        mEntries[entry] = mEntries[entry + 1];
    }
    --mCount;
}

// Removes the first match for a name already in the table.
void cHashTable::Remove(const char* name)
{
    int index;
    Find(index, name, 0);
    RemoveAt(index);
}

// Removes the first match for a precomputed hash already in the table.
void cHashTable::Remove(unsigned int hash)
{
    int index;
    Find(index, hash);
    RemoveAt(index);
}

// This build does not keep the original names alongside the hash keys.
void cHashTable::RecordKey(int, const char*, int)
{
}

extern const char lbl_80605504[];

// Inserts a precomputed hash and records its payload words.
void cHashTable::SetEntry(int first, int second, unsigned int hash)
{
    int index = InsertHash(hash);
    SetValues(first, second, index);
    RecordKey(index, lbl_80605504, 0);
}

// Inserts the hash for the name and records the entry's two payload words.
void cHashTable::SetEntry(int first, int second, const char* name, int length)
{
    int index = InsertHash(HashString(name, length));
    SetValues(first, second, index);
    RecordKey(index, name, length);
}

// Reads the two values stored alongside a table key.
void cHashTable::GetValues(int& first, int& second, int index)
{
    first = mEntries[index].mFirst;
    second = mEntries[index].mSecond;
}

// Replaces both values without changing the entry's key or order.
void cHashTable::SetValues(int first, int second, int index)
{
    mEntries[index].mFirst = first;
    mEntries[index].mSecond = second;
}

// Finds the matching range for a precomputed hash. A miss reports index -1.
int cHashTable::Find(int& index, unsigned int hash)
{
    int count = Search(hash, index);
    if (!count) {
        index = -1;
    }
    return count;
}

// A zero name length uses the complete NUL-terminated name.
int cHashTable::Find(int& index, const char* name, int length)
{
    return Find(index, HashString(name, length));
}

// Returns both values from the first matching entry, or -1 values on a miss.
int cHashTable::FindValues(int& first, int& second, unsigned int hash)
{
    first = -1;
    second = -1;
    int index;
    if (Find(index, hash)) {
        GetValues(first, second, index);
        return 1;
    }
    return 0;
}

// Looks up the values for a full name or a bounded name fragment.
int cHashTable::FindValues(int& first, int& second, const char* name, int length)
{
    return FindValues(first, second, HashString(name, length));
}

// Rewrites each active hash in place and keeps the payload words.
void cHashTable::RemapHashes(cHashTableHashMapper& mapper)
{
    for (int i = 0; i < mCount; ++i) {
        mEntries[i].mHash = mapper.Remap(mEntries[i].mHash);
    }
}

// Replaces the first matching entry's payload if the key already exists.
void cHashTable::ReplaceValues(int first, int second, unsigned int hash)
{
    int index;
    if (Find(index, hash)) {
        SetValues(first, second, index);
    }
}

// Returns the first stored value, using -1 for an unknown hash.
int cHashTable::GetFirstValue(unsigned int hash)
{
    int first, second;
    return FindValues(first, second, hash) ? first : -1;
}

// Returns the first stored value, using -1 for an unknown name.
int cHashTable::GetFirstValue(const char* name, int length)
{
    int first, second;
    return FindValues(first, second, name, length) ? first : -1;
}

// Reads the first payload word when the caller already has the table index.
int cHashTable::GetFirstValueAt(int index)
{
    int first, second;
    GetValues(first, second, index);
    return first;
}

// Stages one entry after the sorted prefix until SortEntries publishes the new count.
void cHashTable::AppendUnsorted(int first, int second, unsigned int hash)
{
    if (mUnsortedCount < mCount) {
        mUnsortedCount = mCount;
    }
    mEntries[mUnsortedCount].mHash = hash;
    int count = mCount;
    mCount = mUnsortedCount + 1;
    SetValues(first, second, mUnsortedCount);
    RecordKey(mUnsortedCount, lbl_80605504, 0);
    mCount = count;
    ++mUnsortedCount;
}

// Orders entries by their signed hash key for binary search.
int cHashTable::CompareHashes(const void* left, const void* right)
{
    int a = ((const Entry*)left)->mHash;
    int b = ((const Entry*)right)->mHash;
    if (a < b) {
        return -1;
    }
    if (a == b) {
        return 0;
    }
    return 1;
}

// Makes the appended entries visible to binary search and resets the append cursor.
void cHashTable::SortEntries()
{
    if (mUnsortedCount < mCount) {
        mUnsortedCount = mCount;
    }
    qsort(mEntries, mUnsortedCount, sizeof(Entry), CompareHashes);
    mCount = mUnsortedCount;
    mUnsortedCount = 0;
}

// Stores the table through a binary writer at the current cursor.
void cHashTable::WriteToBuffer(char*& cursor)
{
    DatabaseBufferWriter writer;
    Transfer(cursor, writer);
}

// Loads table entries through a binary reader at the current cursor.
void cHashTable::ReadFromBuffer(char*& cursor)
{
    DatabaseBufferReader reader;
    Transfer(cursor, reader);
}

extern cLibNodeLink lbl_806E4684[1024];

void ClearLibNodeLink(int index);
void ReleaseLibNodeLink(int index);

// A new node starts without incoming or outgoing links.
cLibNode::cLibNode()
{
    ClearLinks();
}

// Remove each reciprocal connection before the node's storage goes away.
cLibNode::~cLibNode()
{
    DetachLinks();
}

// Unlink the node from its neighbors before resetting its two list heads.
void cLibNode::DetachLinks()
{
    for (int index = mInt00; index != -1; ) {
        int next = lbl_806E4684[index].mNext;
        lbl_806E4684[index].mNode->RemoveIncomingLink(lbl_806E4684[index].mReciprocal);
        RemoveOutgoingLink(index);
        index = next;
    }
    for (int index = mInt04; index != -1; ) {
        int next = lbl_806E4684[index].mNext;
        lbl_806E4684[index].mNode->RemoveOutgoingLink(lbl_806E4684[index].mReciprocal);
        RemoveIncomingLink(index);
        index = next;
    }
    ClearLinks();
}

// A list head of -1 marks an unlinked node.
void cLibNode::ClearLinks()
{
    mInt04 = mInt00 = -1;
}

// Prepares the shared link pool before any nodes are connected.
void InitLibNodeLinks()
{
    for (int i = 0; i < 1024; ++i) {
        ClearLibNodeLink(i);
    }
}

// Resets and returns the first available slot, or -1 if the pool is exhausted.
int FindFreeLibNodeLink()
{
    for (int i = 0; i < 1024; ++i) {
        if (lbl_806E4684[i].mFree) {
            ClearLibNodeLink(i);
            return i;
        }
    }
    return -1;
}

// Marks a slot reusable and clears its neighbor and reciprocal indices.
void ClearLibNodeLink(int index)
{
    lbl_806E4684[index].mReciprocal = -1;
    lbl_806E4684[index].mNode = 0;
    lbl_806E4684[index].mFree = 1;
    lbl_806E4684[index].mNext = -1;
    lbl_806E4684[index].mPrevious = -1;
}

// Reconnects the adjoining slots before returning this slot to the pool.
void ReleaseLibNodeLink(int index)
{
    if (!lbl_806E4684[index].mFree) {
        int previous = lbl_806E4684[index].mPrevious;
        int next = lbl_806E4684[index].mNext;
        if (previous != -1) {
            lbl_806E4684[previous].mNext = next;
        }
        if (next != -1) {
            lbl_806E4684[next].mPrevious = previous;
        }
        ClearLibNodeLink(index);
    }
}

// Inserts a connection after the current head, or establishes the head of an empty list.
static int InsertLibNodeLink(int* head, cLibNode* node)
{
    int index = FindFreeLibNodeLink();
    int next = -1;
    int previous = -1;
    if (*head != -1) {
        next = lbl_806E4684[*head].mNext;
        if (next != -1) {
            lbl_806E4684[next].mPrevious = index;
        }
        lbl_806E4684[*head].mNext = index;
        previous = *head;
    } else {
        *head = index;
    }
    lbl_806E4684[index].mNode = node;
    lbl_806E4684[index].mFree = 0;
    lbl_806E4684[index].mNext = next;
    lbl_806E4684[index].mPrevious = previous;
    return index;
}

// Adds the incoming half of a connection and remembers the opposite slot.
int AddIncomingLibNodeLink(cLibNode* node, cLibNode* source, int outgoingLink)
{
    int index = InsertLibNodeLink(&node->mInt04, source);
    lbl_806E4684[index].mReciprocal = outgoingLink;
    return index;
}

// Attaches source and destination in both directions unless they are already connected.
void ConnectLibNodes(cLibNode* source, cLibNode* destination)
{
    for (int link = source->mInt00; link != -1; link = lbl_806E4684[link].mNext) {
        if (lbl_806E4684[link].mNode == destination) {
            return;
        }
    }
    int outgoing = InsertLibNodeLink(&source->mInt00, destination);
    int incoming = AddIncomingLibNodeLink(destination, source, outgoing);
    lbl_806E4684[outgoing].mReciprocal = incoming;
}

// Advances the incoming head if the released slot was first in that list.
void cLibNode::RemoveIncomingLink(int index)
{
    if (mInt04 == index) {
        mInt04 = lbl_806E4684[index].mNext;
    }
    ReleaseLibNodeLink(index);
}

// Advances the outgoing head if the released slot was first in that list.
void cLibNode::RemoveOutgoingLink(int index)
{
    if (mInt00 == index) {
        mInt00 = lbl_806E4684[index].mNext;
    }
    ReleaseLibNodeLink(index);
}

// Names with an explicit length also stop at a NUL. With no length, an empty name has ID 0.
unsigned int HashString(const char* str, int len)
{
    unsigned int hash = 5381;
    int ch = *str;
    if (len) {
        while (ch != 0 && len != 0) {
            hash = hash * 33 + ch;
            --len;
            ch = *++str;
        }
        return hash;
    }
    if (ch) {
        do {
            hash = hash * 33 + ch;
            ch = *++str;
        } while (ch);
        return hash;
    }
    return 0;
}

// Measures a token up to the requested separator or the string terminator.
void MeasureToken(const char* str, char sep, int* len)
{
    const char* end = str;
    while (*end != sep && *end) {
        ++end;
    }
    *len = end - str;
}

// Copies up to the separator or the destination limit. Capacity includes the NUL.
void CopyToken(const char* str, int len, char* token, int capacity, char sep, int* tokenLen)
{
    if (len && capacity) {
        int full = 0;
        const char* cursor = str;
        *tokenLen = 0;
        while (*cursor && !full && *cursor != sep) {
            ++cursor;
            if (++*tokenLen == capacity) {
                full = 1;
            }
        }
        if (full) {
            --*tokenLen;
        }
        if (*tokenLen) {
            memcpy(token, str, *tokenLen);
        }
        token[*tokenLen] = '\0';
    }
}

// Returns a view into the next token. A skipped separator does not count against the token budget.
void SplitToken(const char** str, int* len, char sep, const char** token, int* tokenLen)
{
    *tokenLen = 0;
    *token = *str;
    if (*len) {
        while (*len && **str && **str != sep) {
            ++*str;
            ++*tokenLen;
            --*len;
        }
    } else {
        *token = 0;
    }
    if (**str == sep && sep != '\0') {
        ++*str;
    }
}

// Copies the leading graphic ASCII bytes, leaving room for the output's terminator.
void CopyGraphicToken(const char* str, int len, char* token, int capacity, int* tokenLen)
{
    if (len && capacity) {
        int full = 0;
        *tokenLen = 0;
        while (!full && (unsigned int)((unsigned char)str[*tokenLen] - '!') <= '}' - '!') {
            if (++*tokenLen == capacity) {
                full = 1;
            }
        }
        if (full) {
            --*tokenLen;
        }
        if (*tokenLen) {
            memcpy(token, str, *tokenLen);
        }
        token[*tokenLen] = '\0';
    }
}

// Moves the input cursor to a separator only when it appears within the supplied span.
void FindTokenSeparator(const char** str, unsigned int len, char sep)
{
    unsigned int i = 0;
    int found = 0;
    for (; i < len; ++i) {
        if ((*str)[i] == sep) {
            found = 1;
            break;
        }
    }
    if (found) {
        *str += i;
    }
}

// Advances the cursor past the first occurrence of a delimiter string within the scan limit.
void SkipPastToken(const char** str, unsigned int len, const char* token, unsigned int tokenLen)
{
    int found = 0;
    unsigned int i = 0;
    while (i + tokenLen < len) {
        if (strncmp(*str + i, token, tokenLen) == 0) {
            found = 1;
            break;
        }
        ++i;
    }
    if (found) {
        *str += i + tokenLen;
    }
}

// Drops the non-graphic prefix at the requested offset and returns the bytes skipped.
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start)
{
    while (start < len && ((unsigned char)str[start] < '!' || (unsigned char)str[start] > '~')) {
        ++start;
    }
    if (start == 0) {
        return 0;
    }

    unsigned int dst = 0;
    for (unsigned int src = start; src < len; ++src, ++dst) {
        if ((str[dst] = str[src]) == '\0') {
            break;
        }
    }
    str[dst] = '\0';
    return start;
}

// Counts the characters before either the separator or the end of the string.
int GetTokenLength(const char* str, char sep)
{
    int len = 0;
    while (*str != sep && *str != '\0') {
        ++str;
        ++len;
    }
    return len;
}

// Counts the leading ASCII letters, digits and underscores in an identifier.
int GetIdentifierLength(const char* str)
{
    const char* end = str;
    for (int ch = *end; (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                         (ch >= '0' && ch <= '9') || ch == '_'; ch = *++end) {
    }
    return end - str;
}

// Skips leading non-hex bytes and accumulates hexadecimal digits up to the supplied limit.
unsigned int ReadHexNumber(const char* str, int len)
{
    int ch = *str;
    unsigned int value = 0;
    const char* end = str + 30;
    if (len) {
        end = str + len;
    }
    while (!(ch >= '0' && ch <= '9') && !(ch >= 'A' && ch <= 'F') &&
           !(ch >= 'a' && ch <= 'f') && ch && str < end) {
        ch = *++str;
    }

    int hasPrefix = 0;
    for (; str < end; ch = *++str) {
        if (ch >= '0' && ch <= '9') {
            value = value * 16 + (ch - '0');
        } else if (ch >= 'a' && ch <= 'f') {
            value = value * 16 + (ch - 'a' + 10);
        } else if (ch >= 'A' && ch <= 'F') {
            value = value * 16 + (ch - 'A' + 10);
        } else if (ch == 'x' && value == 0 && !hasPrefix) {
            hasPrefix = 1;
        } else {
            break;
        }
    }
    return value;
}

// Consumes a carriage-return line and clamps the remaining byte count at zero.
void SkipTextLine(const char** str, unsigned int* len)
{
    const char* start = *str;
    const char* end = start;
    unsigned int count = 0;
    while (*end != '\r' && end < start + *len) {
        ++end;
        ++count;
    }
    *str = ++end;
    if (*len >= count + 1) {
        *len -= count + 1;
    } else {
        *len = 0;
    }
}

// Returns the angle in radians, or zero for very short vectors or nearly equal directions.
float AngleBetweenVectors(const COORD3& first, const COORD3& second)
{
    float firstLength = v3length(&first);
    float secondLength = v3length(&second);
    if (firstLength <= 0.000001f || secondLength <= 0.000001f)
        return 0.0f;

    float cosine = (first.x * second.x + first.y * second.y + first.z * second.z) /
                   (firstLength * secondLength);
    if (!(cosine <= 0.9999 || cosine >= 1.0001))
        return 0.0f;
    return acosf(cosine);
}

// The default quaternion is the all-zero value used for an unset rotation.
cQuat::cQuat()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 0.0f;
}

// Copies the full stored rotation.
cQuat::cQuat(const cQuat& q)
{
    *this = q;
}

// Supplies a rotation directly as its vector and scalar components.
cQuat::cQuat(float xValue, float yValue, float zValue, float wValue)
{
    x = xValue;
    y = yValue;
    z = zValue;
    w = wValue;
}

// Computes a factorial and prints the base factor to standard output.
int Factorial(int n)
{
    int result;
    if (n <= 1) {
        printf("1");
        result = 1;
    } else {
        result = n * Factorial(n - 1);
    }
    return result;
}

// How far the point is in front of the plane, below 0 behind it.
float SignedPlaneOffset(const COORD3& point, const cPlane& plane)
{
    float offset = point.x * plane.mNormal.x + point.y * plane.mNormal.y +
                   point.z * plane.mNormal.z - plane.mDistance;
    return offset;
}

// Applies the quaternion's rotation to the vector in place.
void RotateVectorByQuaternion(const cQuat& rotation, COORD3& vector)
{
    EAGL::Transform transform;
    transform.BuildQT(rotation.x, rotation.y, rotation.z, rotation.w, 0.0f, 0.0f, 0.0f);
    transform.TransformPoint(vector, vector);
}

// Extracts the X-axis angle using the animation library's axis convention.
float QuaternionRoll(const cQuat& rotation)
{
    float ww = rotation.w * rotation.w;
    float xx = rotation.x * rotation.x;
    float yy = rotation.y * rotation.y;
    float zz = rotation.z * rotation.z;
    float angle = atan2f(xx + yy - zz - ww, 2.0f * (rotation.y * rotation.z + rotation.x * rotation.w));
    return angle;
}

extern const float lbl_806056B8;

// Converts the quaternion to the animation library's three angles in radians.
COORD3 QuaternionToAngles(const cQuat& rotation)
{
    COORD3 angles;
    float ww = rotation.w * rotation.w;
    float xx = rotation.x * rotation.x;
    float yy = rotation.y * rotation.y;
    float zz = rotation.z * rotation.z;
    angles.x = atan2f(2.0f * (rotation.x * rotation.y + rotation.z * rotation.w), xx - yy - zz + ww);
    angles.y = atan2f(2.0f * (rotation.y * rotation.z + rotation.x * rotation.w), -xx - yy + zz + ww);
    angles.z = asinf((rotation.x * rotation.z - rotation.y * rotation.w) * lbl_806056B8);
    return angles;
}

// Releases the owned array.
cOwnedArrayStorage::~cOwnedArrayStorage()
{
    delete[] mArray;
}
