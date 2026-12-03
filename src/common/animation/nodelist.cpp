#include "common/animation/animactor.h"

// Active nodes carry a client and its insertion priority. Block headers and free nodes only use
// the links.
struct cNodeListEntry {
    cAnimClient* mClient;
    int mPriority;
    cNodeListEntry* mNext;
    cNodeListEntry* mPrevious;
};

// Detaches the node from a list and clears its payload and links.
extern "C" void fn_802A66A0(cNodeList* list, cNodeListEntry* node, cNodeListEntry** head);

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
        fn_802A66A0(this, node, &mActive);
        Link(0, mFree, &mFree, node);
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
