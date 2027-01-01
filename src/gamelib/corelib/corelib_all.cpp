// The core library: memory, text and quaternion helpers.
#include "common/animation/quaternion.h"
#include "common/database/picklist.h"
#include "gamelib/corelib/animationstate.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/corelib/heapregistry.h"
#include "gamelib/corelib/libnode.h"
#include "gamelib/corelib/libnodelinks.h"
#include "gamelib/corelib/ownedarraystorage.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "math.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

cLibNodeLink cLibNodeLink::sLinks[kMaxLinks];

void* MemoryXAlloc(int tag, const char* name, unsigned int size, cMemHeap* heap);
int ReportDiagnostic(const char* format, ...);
void FreeHeapBlock(void* block);
int PrintDiagnostic(const char* text);

int gUnusedPoolWords[5] = {0, 0, 0, 0, 0}; // nothing reads it
// The pools of the game's heaps; without it every block comes from a heap itself.
cHeapRegistry* gHeapRegistry = 0;
// Shows the library's messages.
int (*gDiagnosticPrinter)(const char*) = PrintDiagnostic;
// How many entries the hash tables have moved to make room for new ones.
unsigned int gHashTableMoveCount = 0;
int gUnusedHashWord = 0; // nothing reads it

// What the game gives the library when it starts (gamelibhooks.h).
cRenderManager* gLibraryRenderManager = 0;
cLibraryTables* gLibraryTables = 0;
int gPoolMemoryTag = 0;
int gUnusedMemoryTag1 = 0;
int gUnusedMemoryTag2 = 0;
int gUnusedMemoryTag3 = 0;
int gUnusedMemoryTag4 = 0;

// Starts the heap pools. This build has none to start.
void InitHeapPools()
{
}

// Takes a small block from a heap slot's pool, or a larger one from the slot's heap itself. The
// default heap is the last resort.
void* AllocateFromHeapSlot(int tag, const char* name, unsigned int size, int slot, int usePool)
{
    if (!HasHeapRegistry()) {
        return MemoryXAlloc(tag, name, size, (cMemHeap*)MEMORY_DEFAULT_HEAP);
    }
    cHeapRegistry* registry = GetHeapRegistry();
    cAllocationPool* pool = 0;
    cMemHeap* heap = registry->GetHeap(slot);
    if (usePool) {
        pool = registry->GetPool(slot);
    }
    void* block;
    if (pool && size <= registry->GetPoolLimit(slot)) {
        block = pool->Allocate(size);
    } else {
        block = MEM_allocz(name, size, (int)heap);
    }
    if (!block) {
        block = MEM_allocz(name, size, MEMORY_DEFAULT_HEAP);
    }
    return block;
}

// Allocates from the pool of the heap the caller chose, or straight from that heap when it has no
// pool, and fills a fresh block with a pattern that shows up when it is read too early.
void* MemoryXAlloc(int tag, const char* name, unsigned int size, cMemHeap* heap)
{
    if (heap && !((int)heap & MEMORY_DEFAULT_HEAP) && HasHeapRegistry() == 1) {
        int slot = GetHeapRegistry()->FindHeapSlot(heap);
        if (slot != -1) {
            return AllocateFromHeapSlot(tag, name, size, slot, 1);
        }
    }
    void* block = MEM_allocz(name, size, (int)heap);
    if (!block) {
        ReportDiagnostic("MemoryXAlloc(%s) OUT OF MEMORY\n", name);
    }
    MEM_fill(block, 0xBB55BB55, size);
    if (gAllocationHook) {
        gAllocationHook();
    }
    return block;
}

// Gives a block back to the pool it came from, or to the heap after overwriting it.
void FreeHeapBlock(void* block)
{
    if (block) {
        if (HasHeapRegistry() == 1) {
            cAllocationPool* pool = GetHeapRegistry()->FindPool(block);
            if (pool) {
                pool->Free(block);
                return;
            }
        }
        MEM_fill(block, 0xAA55AA55, MEM_size(block));
        MEM_free(block);
    }
}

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

// Returns the active pool registry. A null pointer means pool routing is disabled.
cHeapRegistry* GetHeapRegistry()
{
    return gHeapRegistry;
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

// Finds the pool that owns a block, or 0 when the block came from a heap.
cAllocationPool* cHeapRegistry::FindPool(const void* block)
{
    if (!mPoolState) {
        return 0;
    }
    for (unsigned int key = 0; key < mCount; ++key) {
        cAllocationPool* pool = GetPool(FindSlot(key));
        if (pool && pool->Contains(block)) {
            return pool;
        }
    }
    return 0;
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

// Releases the array the object owns.
cOwnedArray::~cOwnedArray()
{
    delete[] mUnk10;
}

// The default diagnostic destination is standard output.
int PrintDiagnostic(const char* text)
{
    return printf(text);
}

// Formats a diagnostic for the active destination. A null format clears the message.
int ReportDiagnostic(const char* format, ...)
{
    static char message[1024];
    if (format) {
        va_list args;
        va_start(args, format);
        vsprintf(message, format, args);
        va_end(args);
    } else {
        message[0] = '\0';
    }
    if (gDiagnosticPrinter) {
        gDiagnosticPrinter(message);
    }
    return 0;
}

// Releases the backing entries allocated for this table.
cHashTable::~cHashTable()
{
    delete[] mEntries;
}

// Allocates an independent copy of another table's backing entries.
cHashTable::cHashTable(const cHashTable& input, cMemHeap* heap, const char*, int line)
{
    mAllowDuplicates = input.mAllowDuplicates;
    mCapacity = input.mCapacity;
    // FAKEMATCH: nothing reads line. Without it the size below is worked out ahead of the stores above.
    if (line) {
        line = 0;
    }
    mEntries = (Entry*)new (heap) char[mCapacity * sizeof(Entry)];
    mCount = input.mCount;
    MEM_copy(mEntries, input.mEntries, mCapacity * sizeof(Entry));
}

// An empty table with room for a fixed number of keys.
cHashTable::cHashTable(int capacity, cMemHeap* heap, int allowDuplicates, const char*, int line)
{
    mAllowDuplicates = allowDuplicates;
    mCapacity = capacity;
    // FAKEMATCH: nothing reads line. Without it the size below is worked out ahead of the stores above.
    if (line) {
        line = 0;
    }
    mEntries = (Entry*)new (heap) char[capacity * sizeof(Entry)];
    mCount = 0;
    mUnsortedCount = 0;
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
                // The duplicate probes can read one entry past either bound.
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

// Preserves signed-hash ordering when adding a key. Duplicates append to their run.
int cHashTable::InsertHash(unsigned int hash)
{
    int index;
    int count = Search(hash, index);
    if (!count || mAllowDuplicates) {
        index += count;
        for (int entry = mCount - 1; entry >= index; --entry) {
            mEntries[entry + 1] = mEntries[entry];
            ++gHashTableMoveCount;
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

// Inserts a precomputed hash and records its payload words.
void cHashTable::SetEntry(int first, int second, unsigned int hash)
{
    int index = InsertHash(hash);
    SetValues(first, second, index);
    RecordKey(index, "UNKNOWN", 0);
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
    RecordKey(mUnsortedCount, "UNKNOWN", 0);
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

// Writes the table's room, its count and every entry, the unused ones as zeros, or reads them back
// into the table one by one.
void cHashTable::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 1) {
        unsigned int capacity, count;
        count = mCount;
        capacity = mCapacity;
        int first, second;
        int hash = 0;
        first = 0;
        second = 0;
        transfer.TransferBytes(cursor, &capacity, 4);
        transfer.TransferBytes(cursor, &count, 4);
        memset(cursor, 0, capacity * sizeof(Entry));
        for (unsigned int i = 0; i < capacity; ++i) {
            if (i < count) {
                GetValues(first, second, i);
                hash = mEntries[i].mHash;
            } else {
                hash = first = second = 0;
            }
            transfer.TransferBytes(cursor, &hash, 4);
            transfer.TransferBytes(cursor, &first, 4);
            transfer.TransferBytes(cursor, &second, 4);
        }
    } else if (transfer.GetMode() == 0) {
        int capacity, count;
        capacity = count = 0;
        int i = 0;
        int hash = 0, first = 0, second = 0;
        if (!transfer.GetSkipCopy()) {
            mCount = 0;
        }
        ReadCursorBytes(cursor, &capacity, 4);
        ReadCursorBytes(cursor, &count, 4);
        // FAKEMATCH: nothing reads i; it takes a register of its own beside the counter.
        for (int j = 0; j < capacity; ++j, ++i) {
            transfer.TransferBytes(cursor, &hash, 4);
            transfer.TransferBytes(cursor, &first, 4);
            transfer.TransferBytes(cursor, &second, 4);
            if (hash && !transfer.GetSkipCopy()) {
                SetEntry(first, second, (unsigned int)hash);
            }
        }
    }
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
        int next = cLibNodeLink::sLinks[index].mNext;
        cLibNodeLink::sLinks[index].mNode->RemoveIncomingLink(cLibNodeLink::sLinks[index].mReciprocal);
        RemoveOutgoingLink(index);
        index = next;
    }
    for (int index = mInt04; index != -1; ) {
        int next = cLibNodeLink::sLinks[index].mNext;
        cLibNodeLink::sLinks[index].mNode->RemoveOutgoingLink(cLibNodeLink::sLinks[index].mReciprocal);
        RemoveIncomingLink(index);
        index = next;
    }
    ClearLinks();
}

void ClearLibNodeLink(int index);
void ReleaseLibNodeLink(int index);

// A list head of -1 marks an unlinked node.
void cLibNode::ClearLinks()
{
    mInt04 = mInt00 = -1;
}

// Prepares the shared link pool before any nodes are connected.
void InitLibNodeLinks()
{
    for (int i = 0; i < cLibNodeLink::kMaxLinks; ++i) {
        ClearLibNodeLink(i);
    }
}

// Resets and returns the first available slot, or -1 if the pool is exhausted.
int FindFreeLibNodeLink()
{
    for (int i = 0; i < cLibNodeLink::kMaxLinks; ++i) {
        if (cLibNodeLink::sLinks[i].mFree) {
            ClearLibNodeLink(i);
            return i;
        }
    }
    return -1;
}

// Marks a slot reusable and clears its neighbor and reciprocal indices.
void ClearLibNodeLink(int index)
{
    cLibNodeLink::sLinks[index].mFree = 1;
    cLibNodeLink::sLinks[index].mNext = -1;
    cLibNodeLink::sLinks[index].mPrevious = -1;
    cLibNodeLink::sLinks[index].mReciprocal = -1;
    cLibNodeLink::sLinks[index].mNode = 0;
}

// Reconnects the adjoining slots before returning this slot to the pool.
void ReleaseLibNodeLink(int index)
{
    if (!cLibNodeLink::sLinks[index].mFree) {
        int previous = cLibNodeLink::sLinks[index].mPrevious;
        int next = cLibNodeLink::sLinks[index].mNext;
        if (previous != -1) {
            cLibNodeLink::sLinks[previous].mNext = next;
        }
        if (next != -1) {
            cLibNodeLink::sLinks[next].mPrevious = previous;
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
        next = cLibNodeLink::sLinks[*head].mNext;
        if (next != -1) {
            cLibNodeLink::sLinks[next].mPrevious = index;
        }
        cLibNodeLink::sLinks[*head].mNext = index;
        previous = *head;
    } else {
        *head = index;
    }
    cLibNodeLink::sLinks[index].mNode = node;
    cLibNodeLink::sLinks[index].mFree = 0;
    cLibNodeLink::sLinks[index].mNext = next;
    cLibNodeLink::sLinks[index].mPrevious = previous;
    return index;
}

// Tells every node linked to this one about an event, and then the one more listener, if any.
void RaiseEvent(cLibNode* source, int event, void* payload, int value, cLibNode* listener)
{
    for (int link = source->mInt04; link != -1; link = cLibNodeLink::sLinks[link].mNext) {
        cLibNodeLink::sLinks[link].mNode->HandleEvent(event, payload, value);
    }
    if (listener) {
        listener->HandleEvent(event, payload, value);
    }
}

// Adds the incoming half of a connection and remembers the opposite slot.
int AddIncomingLibNodeLink(cLibNode* node, cLibNode* source, int outgoingLink)
{
    int index = InsertLibNodeLink(&node->mInt04, source);
    cLibNodeLink::sLinks[index].mReciprocal = outgoingLink;
    return index;
}

// Attaches source and destination in both directions unless they are already connected.
void ConnectLibNodes(cLibNode* source, cLibNode* destination)
{
    for (int link = source->mInt00; link != -1; link = cLibNodeLink::sLinks[link].mNext) {
        if (cLibNodeLink::sLinks[link].mNode == destination) {
            return;
        }
    }
    int outgoing = InsertLibNodeLink(&source->mInt00, destination);
    int incoming = AddIncomingLibNodeLink(destination, source, outgoing);
    cLibNodeLink::sLinks[outgoing].mReciprocal = incoming;
}

// Taking one connection apart does nothing in this build.
void DisconnectLibNodes(cLibNode*, cLibNode*)
{
}

// Advances the incoming head if the released slot was first in that list.
void cLibNode::RemoveIncomingLink(int index)
{
    if (mInt04 == index) {
        mInt04 = cLibNodeLink::sLinks[index].mNext;
    }
    ReleaseLibNodeLink(index);
}

// Advances the outgoing head if the released slot was first in that list.
void cLibNode::RemoveOutgoingLink(int index)
{
    if (mInt00 == index) {
        mInt00 = cLibNodeLink::sLinks[index].mNext;
    }
    ReleaseLibNodeLink(index);
}

// Copies the text up to a separator string. Output keeps its last byte for the terminator. full and
// found are never set, so only the breaks end the loop.
void CopyTextToSeparator(const char* text, unsigned int size, char* output, int capacity,
                         const char* separator, unsigned int separatorLength, unsigned int* copied)
{
    if (size && capacity && separatorLength <= size) {
        *copied = 0;
        int full = 0;
        int found = 0;
        while (!found || !full) {
            const char* next = text + *copied;
            if (!*next || !strncmp(next, separator, separatorLength)) {
                break;
            }
            if (*copied == capacity) {
                --*copied;
            }
            output[*copied] = text[*copied];
            ++*copied;
        }
        if (*copied) {
            memcpy(output, text, *copied);
        }
        output[*copied] = '\0';
    }
}

// Copies the text up to the first of several separator characters. full is never set.
void CopyTextToAnySeparator(const char* text, unsigned int size, char* output,
                            unsigned int capacity,
                            const char* separators, unsigned int separatorCount, int* copied)
{
    if (size && capacity) {
        *copied = 0;
        int full = 0;
        int found = 0;
        while ((!found || !full) && *copied < capacity - 1) {
            const char* next = text + *copied;
            for (unsigned int i = 0; i <= separatorCount; ++i) {
                if (*next == separators[i]) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                break;
            }
            ++*copied;
        }
        if (*copied) {
            memcpy(output, text, *copied);
        }
        output[*copied] = '\0';
    }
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
    unsigned int i;
    for (i = 0; !found && i + tokenLen < len; ++i) {
        if (strncmp(*str + i, token, tokenLen) == 0) {
            found = 1;
            break;
        }
    }
    if (found) {
        *str += i + tokenLen;
    }
}

// Drops the non-graphic prefix at the requested offset and returns the bytes skipped.
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start)
{
    unsigned int i;
    for (i = start; i < len && ((unsigned char)str[i] < '!' || (unsigned char)str[i] > '~'); ++i) {
        ++start;
    }
    if (start == 0) {
        return 0;
    }

    i = 0;
    for (unsigned int src = start; src < len; ++src, ++i) {
        if ((str[i] = str[src]) == '\0') {
            break;
        }
    }
    str[i] = '\0';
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
            value <<= 4;
            value += ch - '0';
        } else if (ch >= 'a' && ch <= 'f') {
            value <<= 4;
            value += ch - 'a' + 10;
        } else if (ch >= 'A' && ch <= 'F') {
            value <<= 4;
            value += ch - 'A' + 10;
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

// The zero vectors and the axes that the game's code shares, and the values that stand for no place.
extern const COORD2 gZeroCoord2 = {0.0f, 0.0f};
extern const COORD2 gUnitX2 = {1.0f, 0.0f};
extern const COORD2 gUnitY2 = {0.0f, 1.0f};
extern const COORD2 gNoCoords2 = {-500.0f, -500.0f}; // nothing reads it

extern const COORD3 gZeroCoord3 = {0.0f, 0.0f, 0.0f};
extern const COORD3 gUnitX = {1.0f, 0.0f, 0.0f};
extern const COORD3 gUnitY = {0.0f, 1.0f, 0.0f};
extern const COORD3 gUnitZ = {0.0f, 0.0f, 1.0f};
extern const COORD3 gNoCoords = {-500.0f, -500.0f, -500.0f};

extern const COORD4 gZeroCoord4 = {0.0f, 0.0f, 0.0f, 0.0f};
extern const COORD4 kUnitX4 = {1.0f, 0.0f, 0.0f, 0.0f};
extern const COORD4 kUnitY4 = {0.0f, 1.0f, 0.0f, 0.0f};
extern const COORD4 kUnitZ4 = {0.0f, 0.0f, 1.0f, 0.0f};
extern const COORD4 gNoCoords4 = {-500.0f, -500.0f, -500.0f, -500.0f}; // nothing reads it

// The default quaternion is the all-zero value used for an unset rotation.
cQuat::cQuat()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 0.0f;
}

// Takes the four components as they stand.
cQuat::cQuat(const COORD4& q)
{
    *(COORD4*)this = q;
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

// Supplies the vector part as a point and the scalar beside it.
cQuat::cQuat(float scalar, const COORD3& vector)
{
    COORD4 value = { vector.x, vector.y, vector.z, scalar };
    *(COORD4*)this = value;
}

// Applies the quaternion's rotation to the vector in place.
void RotateVectorByQuaternion(const cQuat& rotation, COORD3& vector)
{
    EAGL::Transform transform;
    transform.BuildQT(rotation.x, rotation.y, rotation.z, rotation.w, 0.0f, 0.0f, 0.0f);
    transform.TransformPoint(vector, vector);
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

// The point on the segment from start to end that is nearest to point. time, if given, gets the
// value that goes with that place, between startTime and endTime.
COORD3 NearestPointOnSegment(const COORD3& start, const COORD3& end, const COORD3& point,
                             float startTime, float endTime, float* time)
{
    COORD3 direction = Subtract(end, start);
    float length = Length(direction);
    float inverse = 1.0f / length;
    ScaleBy(direction, inverse);
    COORD3 offset = Subtract(point, start);
    float along = DotProduct(offset, direction);
    if (along < 0.0f) {
        if (time) {
            *time = startTime;
        }
        return start;
    }
    if (along <= length) {
        if (time) {
            *time = startTime + (endTime - startTime) * along * inverse;
        }
        return Add(start, Scale(direction, along));
    }
    if (time) {
        *time = endTime;
    }
    return end;
}

// Which side of zero a distance is on: 1, -1, or 0 for zero itself.
inline float SideOfZero(float value)
{
    if (value > 0.0f) {
        return 1.0f;
    }
    if (value < 0.0f) {
        return -1.0f;
    }
    return 0.0f;
}

// Finds where the path between two points goes through a plane, and when. Reports 0 when both
// points are on the same side; point is then the nearer of the two.
int FindSegmentPlaneCrossing(const COORD3& start, const COORD3& end, const cPlane& plane,
                             COORD3& point, float startTime, float endTime, float* time)
{
    COORD3 origin = Scale(plane.mNormal, plane.mDistance);
    float startOffset = DotProduct(Subtract(start, origin), plane.mNormal);
    float endOffset = DotProduct(Subtract(end, origin), plane.mNormal);
    if (SideOfZero(startOffset) != SideOfZero(endOffset)) {
        float fraction = -startOffset / (endOffset - startOffset);
        point = Add(start, Scale(Subtract(end, start), fraction));
        if (time) {
            *time = startTime + (endTime - startTime) * fraction;
        }
        return 1;
    } else if (Abs(startOffset) < Abs(endOffset)) {
        point = start;
        if (time) {
            *time = startTime;
        }
    } else {
        point = end;
        if (time) {
            *time = endTime;
        }
    }
    return 0;
}

// How far the point is in front of the plane, below 0 behind it.
float SignedPlaneOffset(const COORD3& point, const cPlane& plane)
{
    float offset = point.x * plane.mNormal.x + point.y * plane.mNormal.y +
                   point.z * plane.mNormal.z - plane.mDistance;
    return offset;
}

// The plane through a point, facing along normal, which need not be a unit vector.
cPlane MakePlane(const COORD3& point, const COORD3& normal)
{
    cPlane plane;
    plane.mNormal = Normalize(normal);
    plane.mDistance = DotProduct(point, plane.mNormal);
    return plane;
}

// The plane through three points.
cPlane MakePlane(const COORD3& a, const COORD3& b, const COORD3& c)
{
    COORD3 first = Subtract(b, a);
    COORD3 second = Subtract(c, a);
    return MakePlane(a, CrossProduct(first, second));
}

// The turn by angle around an axis of any length.
cQuat QuatFromAxisAngle(const COORD3& axis, float angle)
{
    cQuat q(cosf(angle * 0.5f), Scale(Normalize(axis), sinf(angle * 0.5f)));
    return q;
}

// How far a point is from the endless line through two others. nearest gets the point on the line
// it is measured to.
float DistanceToLine(const COORD3& start, const COORD3& end, const COORD3& point, COORD3& nearest)
{
    COORD3 direction = Subtract(end, start);
    float along = (direction.x * point.x - direction.x * start.x) +
                  (direction.y * point.y - direction.y * start.y) +
                  (direction.z * point.z - direction.z * start.z);
    along /= direction.x * direction.x + direction.y * direction.y + direction.z * direction.z;
    nearest.x = start.x + along * (end.x - start.x);
    nearest.y = start.y + along * (end.y - start.y);
    nearest.z = start.z + along * (end.z - start.z);
    return Length(Subtract(point, nearest));
}

// The square of the distance between two segments. The squared distance is a quadratic in the two
// fractions, so its lowest point is found first and then moved to the edge of the unit square it
// is outside of.
float SegmentDistanceSquared(const COORD3& start, const COORD3& end, const COORD3& otherStart,
                             const COORD3& otherEnd, float* along, float* otherAlong)
{
    COORD3 offset = Subtract(start, otherStart);
    COORD3 direction = Subtract(end, start);
    COORD3 otherDirection = Subtract(otherEnd, otherStart);
    float a00 = DotProduct(direction, direction);
    float a01 = -DotProduct(direction, otherDirection);
    float a11 = DotProduct(otherDirection, otherDirection);
    float b0 = DotProduct(direction, offset);
    float c = DotProduct(offset, offset);
    float determinant = Abs(a00 * a11 - a01 * a01);
    float b1;
    float distance;
    float slope;

    if (determinant >= 0.0001f) {
        b1 = -DotProduct(offset, otherDirection);
        *along = a01 * b1 - a11 * b0;
        *otherAlong = a01 * b0 - a00 * b1;
        if (*along >= 0.0f) {
            if (*along <= determinant) {
                if (*otherAlong >= 0.0f) {
                    if (*otherAlong <= determinant) {
                        // Both nearest points are inside their segments.
                        float inverse = 1.0f / determinant;
                        *along *= inverse;
                        *otherAlong *= inverse;
                        distance = *along * (a00 * *along + a01 * *otherAlong + 2.0f * b0) +
                                   *otherAlong * (a01 * *along + a11 * *otherAlong + 2.0f * b1) + c;
                    } else {
                        *otherAlong = 1.0f;
                        slope = a01 + b0;
                        if (slope >= 0.0f) {
                            *along = 0.0f;
                            distance = a11 + 2.0f * b1 + c;
                        } else if (-slope >= a00) {
                            *along = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b1 + slope);
                        } else {
                            *along = -slope / a00;
                            distance = slope * *along + a11 + 2.0f * b1 + c;
                        }
                    }
                } else {
                    *otherAlong = 0.0f;
                    if (b0 >= 0.0f) {
                        *along = 0.0f;
                        distance = c;
                    } else if (-b0 >= a00) {
                        *along = 1.0f;
                        distance = a00 + 2.0f * b0 + c;
                    } else {
                        *along = -b0 / a00;
                        distance = b0 * *along + c;
                    }
                }
            } else {
                if (*otherAlong >= 0.0f) {
                    if (*otherAlong <= determinant) {
                        *along = 1.0f;
                        slope = a01 + b1;
                        if (slope >= 0.0f) {
                            *otherAlong = 0.0f;
                            distance = a00 + 2.0f * b0 + c;
                        } else if (-slope >= a11) {
                            *otherAlong = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b0 + slope);
                        } else {
                            *otherAlong = -slope / a11;
                            distance = slope * *otherAlong + a00 + 2.0f * b0 + c;
                        }
                    } else {
                        slope = a01 + b0;
                        if (-slope <= a00) {
                            *otherAlong = 1.0f;
                            if (slope >= 0.0f) {
                                *along = 0.0f;
                                distance = a11 + 2.0f * b1 + c;
                            } else {
                                *along = -slope / a00;
                                distance = slope * *along + a11 + 2.0f * b1 + c;
                            }
                        } else {
                            *along = 1.0f;
                            slope = a01 + b1;
                            if (slope >= 0.0f) {
                                *otherAlong = 0.0f;
                                distance = a00 + 2.0f * b0 + c;
                            } else if (-slope >= a11) {
                                *otherAlong = 1.0f;
                                distance = a00 + a11 + c + 2.0f * (b0 + slope);
                            } else {
                                *otherAlong = -slope / a11;
                                distance = slope * *otherAlong + a00 + 2.0f * b0 + c;
                            }
                        }
                    }
                } else {
                    if (-b0 < a00) {
                        *otherAlong = 0.0f;
                        if (b0 >= 0.0f) {
                            *along = 0.0f;
                            distance = c;
                        } else {
                            *along = -b0 / a00;
                            distance = b0 * *along + c;
                        }
                    } else {
                        *along = 1.0f;
                        slope = a01 + b1;
                        if (slope >= 0.0f) {
                            *otherAlong = 0.0f;
                            distance = a00 + 2.0f * b0 + c;
                        } else if (-slope >= a11) {
                            *otherAlong = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b0 + slope);
                        } else {
                            *otherAlong = -slope / a11;
                            distance = slope * *otherAlong + a00 + 2.0f * b0 + c;
                        }
                    }
                }
            }
        } else {
            if (*otherAlong >= 0.0f) {
                if (*otherAlong <= determinant) {
                    *along = 0.0f;
                    if (b1 >= 0.0f) {
                        *otherAlong = 0.0f;
                        distance = c;
                    } else if (-b1 >= a11) {
                        *otherAlong = 1.0f;
                        distance = a11 + 2.0f * b1 + c;
                    } else {
                        *otherAlong = -b1 / a11;
                        distance = b1 * *otherAlong + c;
                    }
                } else {
                    slope = a01 + b0;
                    if (slope < 0.0f) {
                        *otherAlong = 1.0f;
                        if (-slope >= a00) {
                            *along = 1.0f;
                            distance = a00 + a11 + c + 2.0f * (b1 + slope);
                        } else {
                            *along = -slope / a00;
                            distance = slope * *along + a11 + 2.0f * b1 + c;
                        }
                    } else {
                        *along = 0.0f;
                        if (b1 >= 0.0f) {
                            *otherAlong = 0.0f;
                            distance = c;
                        } else if (-b1 >= a11) {
                            *otherAlong = 1.0f;
                            distance = a11 + 2.0f * b1 + c;
                        } else {
                            *otherAlong = -b1 / a11;
                            distance = b1 * *otherAlong + c;
                        }
                    }
                }
            } else {
                if (b0 < 0.0f) {
                    *otherAlong = 0.0f;
                    if (-b0 >= a00) {
                        *along = 1.0f;
                        distance = a00 + 2.0f * b0 + c;
                    } else {
                        *along = -b0 / a00;
                        distance = b0 * *along + c;
                    }
                } else {
                    *along = 0.0f;
                    if (b1 >= 0.0f) {
                        *otherAlong = 0.0f;
                        distance = c;
                    } else if (-b1 >= a11) {
                        *otherAlong = 1.0f;
                        distance = a11 + 2.0f * b1 + c;
                    } else {
                        *otherAlong = -b1 / a11;
                        distance = b1 * *otherAlong + c;
                    }
                }
            }
        }
    } else {
        // The segments are parallel.
        if (a01 > 0.0f) {
            // They point in opposite directions.
            if (b0 >= 0.0f) {
                *along = 0.0f;
                *otherAlong = 0.0f;
                distance = c;
            } else if (-b0 <= a00) {
                *along = -b0 / a00;
                *otherAlong = 0.0f;
                distance = b0 * *along + c;
            } else {
                b1 = -DotProduct(offset, otherDirection);
                *along = 1.0f;
                slope = a00 + b0;
                if (-slope >= a01) {
                    *otherAlong = 1.0f;
                    distance = a00 + a11 + c + 2.0f * (a01 + b0 + b1);
                } else {
                    *otherAlong = -slope / a01;
                    distance = a00 + 2.0f * b0 + c +
                               *otherAlong * (a11 * *otherAlong + 2.0f * (a01 + b1));
                }
            }
        } else {
            // They point the same way.
            if (-b0 >= a00) {
                *along = 1.0f;
                *otherAlong = 0.0f;
                distance = a00 + 2.0f * b0 + c;
            } else if (b0 <= 0.0f) {
                *along = -b0 / a00;
                *otherAlong = 0.0f;
                distance = b0 * *along + c;
            } else {
                b1 = -DotProduct(offset, otherDirection);
                *along = 0.0f;
                if (b0 >= -a01) {
                    *otherAlong = 1.0f;
                    distance = a11 + 2.0f * b1 + c;
                } else {
                    *otherAlong = -b0 / a01;
                    distance = c + *otherAlong * (2.0f * b1 + a11 * *otherAlong);
                }
            }
        }
    }
    return Abs(distance);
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
    angles.z = asinf((rotation.x * rotation.z - rotation.y * rotation.w) * -2.0f);
    return angles;
}

// How far a point is from a segment along the ground. squared asks for the square of the distance;
// between, if given, tells whether the nearest place is inside the segment and not one of its ends.
float DistanceToGroundSegment(const COORD3& point, const COORD3& start, const COORD3& end,
                              int squared, int* between)
{
    COORD3 offset = Subtract(point, start);
    COORD3 direction = Subtract(end, start);
    float distance;
    float along = offset.x * direction.x + offset.z * direction.z;
    if (along <= 0.0f) {
        distance = offset.x * offset.x + offset.z * offset.z;
        if (!squared) {
            distance = Sqrt(distance);
        }
        if (between) {
            *between = 0;
        }
    } else {
        float lengthSquared = direction.x * direction.x + direction.z * direction.z;
        if (along >= lengthSquared) {
            offset = Subtract(point, end);
            distance = offset.x * offset.x + offset.z * offset.z;
            if (!squared) {
                distance = Sqrt(distance);
            }
            if (between) {
                *between = 0;
            }
        } else {
            COORD3 side;
            side.x = direction.z;
            side.y = 0.0f;
            side.z = -direction.x;
            side = Normalize(side);
            distance = side.x * offset.x + side.z * offset.z;
            if (squared) {
                distance *= distance;
            } else if (distance < 0.0f) {
                distance = -distance;
            }
            if (between) {
                *between = 1;
            }
        }
    }
    return distance;
}

// The same in three dimensions.
float DistanceToSegment(const COORD3& point, const COORD3& start, const COORD3& end, int squared,
                        int* between)
{
    COORD3 offset = Subtract(point, start);
    COORD3 direction = Subtract(end, start);
    float distance;
    float along = offset.x * direction.x + offset.z * direction.z + offset.y * direction.y;
    if (along <= 0.0f) {
        if (between) {
            *between = 0;
        }
    } else {
        float lengthSquared = DotProduct(direction, direction);
        if (along >= lengthSquared) {
            offset = Subtract(point, end);
            if (between) {
                *between = 0;
            }
        } else {
            ScaleBy(direction, along / lengthSquared);
            SubtractFrom(offset, direction);
            if (between) {
                *between = 1;
            }
        }
    }
    distance = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
    if (!squared) {
        distance = Sqrt(distance);
    }
    return distance;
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

// Rebuilds the three basis vectors for this heading in radians.
void cAnimationState::SetHeading(float heading)
{
    float sine = sinf(heading);
    float cosine = cosf(heading);
    mTransform.m.m44[0][0] = cosine;
    mTransform.m.m44[0][1] = 0.0f;
    mTransform.m.m44[0][2] = -sine;
    mTransform.m.m44[1][0] = 0.0f;
    mTransform.m.m44[1][1] = 1.0f;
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

// Releases the owned array.
cOwnedArrayStorage::~cOwnedArrayStorage()
{
    delete[] mArray;
}

// Lets go of the commands made so far.
cTokenizedCommandFactory::~cTokenizedCommandFactory()
{
    delete[] mBuffer;
    if (mCommands) {
        cTokenizedCommand* command;
        while ((command = mCommands) != 0) {
            mCommands = command->mNext;
            delete command;
        }
    }
}

// The identity rotation.
cQuat gIdentityQuat(1.0f, gZeroCoord3);
// The rotation of an object that has none yet.
cQuat gZeroQuat(gZeroCoord4);
