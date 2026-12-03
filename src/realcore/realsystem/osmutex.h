#ifndef REALCORE_REALSYSTEM_OSMUTEX_H
#define REALCORE_REALSYSTEM_OSMUTEX_H

// The sound middleware uses SDK mutexes through pointers to retail storage.
struct OSMutex;

extern "C" {
void OSInitMutex(OSMutex* mutex);
void OSLockMutex(OSMutex* mutex);
void OSUnlockMutex(OSMutex* mutex);
}

#endif
