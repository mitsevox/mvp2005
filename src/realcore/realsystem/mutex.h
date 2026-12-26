#ifndef REALCORE_REALSYSTEM_MUTEX_H
#define REALCORE_REALSYSTEM_MUTEX_H

// Retail libmatd.a DWARF, InstanceCrowd.o 0x22C7B and 0x22CC6.
typedef struct MUTEX {
    int reserved[7];
} MUTEX;

extern "C" {
int MUTEX_create(MUTEX* mutex);
void MUTEX_destroy(MUTEX* mutex);
void MUTEX_lock(MUTEX* mutex);
void MUTEX_unlock(MUTEX* mutex);
}

#endif
