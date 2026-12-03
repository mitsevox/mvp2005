// Provisional home for the animation node-list operations in the existing unity object.
#include "common/animation/animactor.h"

// Reserves room for the requested total number of pooled nodes.
extern "C" void fn_802A64E8(cNodeList* list, int capacity);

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

// Grows the pool only when no entries remain, then returns a clean entry from the free list.
cNodeListEntry* cNodeList::Acquire()
{
    if (!mFreeCount)
        fn_802A64E8(this, mCapacity + mGrowth);

    cNodeListEntry* node = mFree;
    Detach(node, &mFree);
    --mFreeCount;
    node->Reset();
    return node;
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
