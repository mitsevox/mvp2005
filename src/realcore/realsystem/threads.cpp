#include "realcore/realsystem/realsystem.h"

void InitAlarm();
extern THREAD* g_thMain;

// Translate RealSystem's signed priorities to the SDK's inverted scale.
static OSPriority ThreadRealPriority2GCPriority(int priority) {
    switch (priority) {
        case CRIT_PRIORITY: return OS_PRIORITY_MIN;
        case HIGH_PRIORITY: return 5;
        case ABOVE_PRIORITY: return 10;
        case NORM_PRIORITY: return 16;
        case BELOW_PRIORITY: return 20;
        case LOW_PRIORITY: return 25;
        case IDLE_PRIORITY: return OS_PRIORITY_MAX;
        default: return 16;
    }
}

// Initialize alarm support and remember the thread that initialized RealSystem.
void THREAD_init() {
    InitAlarm();
    g_thMain = (THREAD*)OSGetCurrentThread();
}

// Start a detached thread and report whether the SDK created it.
BOOL THREAD_createparam(THREAD* thread, void* (*entry)(void*), void* parameter,
                        void* stack, int stackSize, int priority) {
    void* stackTop = (u8*)stack + stackSize;
    OSPriority gcPriority = ThreadRealPriority2GCPriority(priority);
    BOOL created = TRUE;
    if (!OSCreateThread((OSThread*)thread, entry, parameter, stackTop, stackSize, gcPriority,
                        OS_THREAD_ATTR_DETACH)) {
        created = FALSE;
    }
    OSResumeThread((OSThread*)thread);
    return created;
}

// Cancel a live thread. The special handle -1 denotes the caller.
void THREAD_destroy(THREAD* thread) {
    if (!THREAD_testexit(thread)) {
        THREAD* target;
        if (thread == (THREAD*)-1) {
            target = (THREAD*)OSGetCurrentThread();
        } else {
            target = thread;
        }
        if (target != 0) {
            OSCancelThread((OSThread*)target);
        }
    }
}

// Wake the thread blocked on this alarm's adjacent signal.
static void SignalThreadDelay(OSAlarm* alarm, OSContext*) {
    SIGNAL_set(&((ThreadDelay*)alarm)->signal);
}

// Yield immediately for zero ticks. Otherwise sleep until the requested delay expires.
void THREAD_yield64(OSTime ticks) {
    if (ticks == 0) {
        OSYieldThread();
    } else {
        ThreadDelay delay;
        SIGNAL_create(&delay.signal);
        OSCreateAlarm(&delay.alarm);
        OSSetAlarm(&delay.alarm, ticks, SignalThreadDelay);
        SIGNAL_wait(&delay.signal);
        OSCancelAlarm(&delay.alarm);
    }
}

// Sleep for the requested whole milliseconds at the SDK timer frequency.
void THREAD_yield(int milliseconds) {
    THREAD_yield64(OSMillisecondsToTicks((OSTime)milliseconds));
}

// Check whether the requested handle resolves to the caller.
BOOL THREAD_iscurrent(THREAD* thread) {
    THREAD* current = (THREAD*)OSGetCurrentThread();
    THREAD* target;
    if (thread == 0) {
        target = g_thMain;
    } else if (thread == (THREAD*)-1) {
        target = (THREAD*)OSGetCurrentThread();
    } else {
        target = thread;
    }
    return current == target;
}

// Set the chosen thread's SDK priority using the RealSystem priority scale.
BOOL THREAD_setpriority(THREAD* thread, int priority) {
    THREAD* target;
    if (thread == 0) {
        target = g_thMain;
    } else if (thread == (THREAD*)-1) {
        target = (THREAD*)OSGetCurrentThread();
    } else {
        target = thread;
    }
    OSSetThreadPriority((OSThread*)target, ThreadRealPriority2GCPriority(priority));
    return TRUE;
}

// Report whether the chosen thread has terminated.
BOOL THREAD_testexit(THREAD* thread) {
    if (thread == 0) {
        thread = g_thMain;
    } else if (thread == (THREAD*)-1) {
        thread = (THREAD*)OSGetCurrentThread();
    }
    return OSIsThreadTerminated((OSThread*)thread) ? TRUE : FALSE;
}

// Poll for termination with a ten-millisecond delay between checks. The second argument is unused.
BOOL THREAD_waitexit(THREAD* thread, int) {
    while (!THREAD_testexit(thread)) {
        THREAD_yield(10);
    }
    return TRUE;
}
