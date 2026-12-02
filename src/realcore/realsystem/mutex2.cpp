// Both SN maps place these routines in mutex2.cpp. Ownership of the next routine
// at 0x80400870 remains unresolved.
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"

// Initialize the SDK mutex used to protect a RealSystem critical section.
BOOL MUTEX_create(MUTEX* mutex) {
    OSInitMutex((OSMutex*)&mutex->reserved[1]);
    return TRUE;
}

// Marks the RealSystem record released without touching the embedded SDK mutex.
void MUTEX_destroy(MUTEX* mutex) {
    MEM_fill(mutex, 0xDEADBEEF, sizeof(mutex->reserved[0]));
}

// Enter the critical section, waiting if another thread owns the mutex.
void MUTEX_lock(MUTEX* mutex) {
    OSLockMutex((OSMutex*)&mutex->reserved[1]);
}

// Release the critical section so another waiting thread can enter it.
void MUTEX_unlock(MUTEX* mutex) {
    OSUnlockMutex((OSMutex*)&mutex->reserved[1]);
}
