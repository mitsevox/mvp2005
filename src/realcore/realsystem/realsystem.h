#ifndef REALSYSTEM_H
#define REALSYSTEM_H

#include "realcore/realsystem/inittmr.h"
#include <dolphin/os/OSAlarm.h>
#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSMutex.h>

// Retail libmatd.a DWARF, InstanceCrowd.o 0x22B6D and 0x22BB9.
typedef struct THREAD {
    int reserved[198];
} THREAD;

// Retail libmatd.a DWARF, InstanceCrowd.o 0x22BF4 and 0x22C40.
typedef struct SIGNAL {
    int reserved[10];
} SIGNAL;

// Retail libmatd.a DWARF, InstanceCrowd.o 0x22C7B and 0x22CC6.
typedef struct MUTEX {
    int reserved[7];
} MUTEX;

// Retail libmatd.a DWARF, InstanceCrowd.o 0x22A0C and 0x22AB5.
typedef enum THREAD_PRIORITY {
    IDLE_PRIORITY = -3,
    LOW_PRIORITY = -2,
    BELOW_PRIORITY = -1,
    NORM_PRIORITY = 0,
    ABOVE_PRIORITY = 1,
    HIGH_PRIORITY = 2,
    CRIT_PRIORITY = 3
} THREAD_PRIORITY;

// A pending thread delay carries a signal next to the alarm that wakes it.
struct ThreadDelay {
    OSAlarm alarm;
    SIGNAL signal;
};

// In progress. CPU_detect writes two words followed by the processor's name.
struct CPUInfo {
    unsigned int unknown00; // CPU_detect clears this word. Its purpose is unresolved.
    unsigned int clock;
    char name[14];
    unsigned char mPad16[2]; // The two bytes after the observed name are unresolved.
};

extern "C" {
void CPU_detect();
void DEBUG_break();
BOOL MEMSYS_validaddress(const void* address, int, int);
void REAL_abortmessage(const char* format, ...);
void REAL_addexit(void (*callback)());
void REAL_removeexit(void (*callback)());
unsigned int TIMER_elapsedticks();
int SYNCTASK_run(void* context);
int TIMER_deadlinepassed();
BOOL SIGNAL_create(SIGNAL* signal);
void SIGNAL_set(SIGNAL* signal);
void SIGNAL_wait(SIGNAL* signal);
BOOL MUTEX_create(MUTEX* mutex);
void MUTEX_destroy(MUTEX* mutex);
void MUTEX_lock(MUTEX* mutex);
void MUTEX_unlock(MUTEX* mutex);
void THREAD_init();
BOOL THREAD_createparam(THREAD* thread, void* (*entry)(void*), void* parameter,
                        void* stack, int stackSize, int priority);
void THREAD_destroy(THREAD* thread);
void THREAD_yield(int milliseconds);
BOOL THREAD_iscurrent(THREAD* thread);
BOOL THREAD_setpriority(THREAD* thread, int priority);
BOOL THREAD_testexit(THREAD* thread);
BOOL THREAD_waitexit(THREAD* thread, int);
}

void THREAD_yield64(OSTime ticks);

#endif
