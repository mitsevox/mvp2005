// Provisional home for the animation node-list operations in the existing unity object.
#include "common/animation/animactor.h"
#include "common/animation/clientgroup.h"

// Passes the call on to every client, those of the lowest priority first.
void cClientGroupList::Update()
{
    for (cNodeListEntry* node = mClients.GetHead(); node; node = node->mNext)
        ((cClientGroup*)node->mClient)->Update();
}

// Puts another group in this one, by priority.
void cClientGroup::AddClient(cClientGroup* client, int priority)
{
    mClients.Insert(client, priority);
}

// Passes the call on to every client, with itself as the parent.
void cClientGroup::UpdateClients(cClientGroup*, float time)
{
    for (cNodeListEntry* node = mClients.GetHead(); node; node = node->mNext)
        ((cClientGroup*)node->mClient)->UpdateClients(this, time);
}

// Starts with room for capacity nodes and takes growth more each time they run out.
cNodeList::cNodeList(int capacity, int growth)
{
    mActive = 0;
    mFree = 0;
    mBlocks = 0;
    mCapacity = 0;
    mFreeCount = 0;
    mGrowth = growth;
    Reserve(capacity);
}

// Frees each array of nodes owned by the pool.
cNodeList::~cNodeList()
{
    cNodeListEntry* block = mBlocks;
    while (block) {
        cNodeListEntry* next = block->mNext;
        delete[] block;
        block = next;
    }
}

// Returns an active node to the head of the free list.
void cNodeList::Recycle(cNodeListEntry* node)
{
    if (node) {
        ++mFreeCount;
        Detach(node, &mActive);
        Link(0, mFree, &mFree, node);
    }
}

cNodeListEntry* cNodeList::Insert(void* client, int priority)
{
    cNodeListEntry* added = Acquire();
    cNodeListEntry* last = 0;
    added->mClient = client;
    added->mPriority = priority;
    for (cNodeListEntry* node = mActive; node; node = node->mNext) {
        if (node->mPriority > priority) {
            Link(node->mPrevious, node, &mActive, added);
            return added;
        }
        last = node;
    }
    Link(last, 0, &mActive, added);
    return added;
}

// The first node of each array only keeps the array on the list the destructor frees.
void cNodeList::Reserve(int capacity)
{
    if (capacity > mCapacity) {
        int count = capacity - mCapacity;
        mCapacity = capacity;
        mFreeCount += count;
        cNodeListEntry* block = new ((cMemHeap*)0) cNodeListEntry[count + 1];
        block->Reset();
        Link(0, mBlocks, &mBlocks, block);
        cNodeListEntry* node = block;
        for (int i = 0; i < count; i++) {
            node++;
            node->Reset();
            Link(0, mFree, &mFree, node);
        }
    }
}

// Grows the pool only when no entries remain, then returns a clean entry from the free list.
cNodeListEntry* cNodeList::Acquire()
{
    if (!mFreeCount)
        Reserve(mCapacity + mGrowth);

    cNodeListEntry* node = mFree;
    Detach(node, &mFree);
    --mFreeCount;
    node->Reset();
    return node;
}

// Joins a node to its neighbors or puts it at the front of the list.
void cNodeList::Link(cNodeListEntry* previous, cNodeListEntry* next, cNodeListEntry** head,
                    cNodeListEntry* node)
{
    if (node) {
        if (previous) {
            previous->mNext = node;
        } else {
            if (!next) {
                next = *head;
            }
            *head = node;
        }
        node->mPrevious = previous;
        node->mNext = next;
        if (next) {
            next->mPrevious = node;
        }
    }
}

// Clears the entry after joining its neighbors so no client data remains on a free node.
void cNodeList::Detach(cNodeListEntry* node, cNodeListEntry** head)
{
    if (node) {
        cNodeListEntry* previous = node->mPrevious;
        cNodeListEntry* next = node->mNext;
        if (previous)
            previous->mNext = next;
        else
            *head = next;
        if (next)
            next->mPrevious = previous;
        node->Reset();
    }
}
