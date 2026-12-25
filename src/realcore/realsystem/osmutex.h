#ifndef REALCORE_REALSYSTEM_OSMUTEX_H
#define REALCORE_REALSYSTEM_OSMUTEX_H

struct OSThread;

// The SDK's mutex: the threads that wait for it, its owner, how often the owner holds it and its place
// in the owner's list.
struct OSMutex {
    OSThread *queueHead;
    OSThread *queueTail;
    OSThread *thread;
    int count;
    OSMutex *next;
    OSMutex *prev;
};

extern "C" {
void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
}

#endif
