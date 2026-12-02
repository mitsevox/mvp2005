#ifndef REALSYSTEM_H
#define REALSYSTEM_H

#include <dolphin/os/OSAlarm.h>
#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSMutex.h>

// In progress. SIGNAL contains an SDK queue and its single payload slot.
struct SIGNAL {
    // The queue begins after an unresolved first word.
    u32 mUnk0;
    OSMessageQueue queue;
    void* message;
};

// In progress. MUTEX contains an SDK mutex and a leading word poisoned on teardown.
struct MUTEX {
    // The create, lock and unlock wrappers leave this word untouched.
    u32 mUnk0;
    OSMutex mutex;
};

// A pending thread delay carries a signal next to the alarm that wakes it.
struct ThreadDelay {
    OSAlarm alarm;
    SIGNAL signal;
};

extern "C" {
BOOL SIGNAL_create(SIGNAL* signal);
void SIGNAL_set(SIGNAL* signal);
void SIGNAL_wait(SIGNAL* signal);
BOOL MUTEX_create(MUTEX* mutex);
void MUTEX_lock(MUTEX* mutex);
void MUTEX_unlock(MUTEX* mutex);
void THREAD_init();
BOOL THREAD_createparam(OSThread* thread, void* (*entry)(void*), void* parameter,
                        void* stack, int stackSize, int priority);
void THREAD_destroy(OSThread* thread);
void THREAD_yield(int milliseconds);
BOOL THREAD_iscurrent(OSThread* thread);
BOOL THREAD_setpriority(OSThread* thread, int priority);
BOOL THREAD_testexit(OSThread* thread);
BOOL THREAD_waitexit(OSThread* thread, int);
}

void THREAD_yield64(OSTime ticks);

#endif
