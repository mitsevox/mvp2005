#include "realcore/realsystem/realsystem.h"

void InitAlarm();
extern OSThread* g_thMain;

// Translate RealSystem's signed priorities to the SDK's inverted scale.
static OSPriority ThreadRealPriority2GCPriority(int priority) {
    switch (priority) {
        case 3: return OS_PRIORITY_MIN;
        case 2: return 5;
        case 1: return 10;
        case 0: return 16;
        case -1: return 20;
        case -2: return 25;
        case -3: return OS_PRIORITY_MAX;
        default: return 16;
    }
}

// Initialize alarm support and remember the thread that initialized RealSystem.
void THREAD_init() {
    InitAlarm();
    g_thMain = OSGetCurrentThread();
}

// Start a detached thread and report whether the SDK created it.
BOOL THREAD_createparam(OSThread* thread, void* (*entry)(void*), void* parameter,
                        void* stack, int stackSize, int priority) {
    void* stackTop = (u8*)stack + stackSize;
    OSPriority gcPriority = ThreadRealPriority2GCPriority(priority);
    BOOL created = TRUE;
    if (!OSCreateThread(thread, entry, parameter, stackTop, stackSize, gcPriority, OS_THREAD_ATTR_DETACH)) {
        created = FALSE;
    }
    OSResumeThread(thread);
    return created;
}

// Cancel a live thread. The special handle -1 denotes the caller.
void THREAD_destroy(OSThread* thread) {
    if (!THREAD_testexit(thread)) {
        OSThread* target;
        if (thread == (OSThread*)-1) {
            target = OSGetCurrentThread();
        } else {
            target = thread;
        }
        if (target != 0) {
            OSCancelThread(target);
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
BOOL THREAD_iscurrent(OSThread* thread) {
    OSThread* current = OSGetCurrentThread();
    OSThread* target;
    if (thread == 0) {
        target = g_thMain;
    } else if (thread == (OSThread*)-1) {
        target = OSGetCurrentThread();
    } else {
        target = thread;
    }
    return current == target;
}

// Set the chosen thread's SDK priority using the RealSystem priority scale.
BOOL THREAD_setpriority(OSThread* thread, int priority) {
    OSThread* target;
    if (thread == 0) {
        target = g_thMain;
    } else if (thread == (OSThread*)-1) {
        target = OSGetCurrentThread();
    } else {
        target = thread;
    }
    OSSetThreadPriority(target, ThreadRealPriority2GCPriority(priority));
    return TRUE;
}

// Report whether the chosen thread has terminated.
BOOL THREAD_testexit(OSThread* thread) {
    if (thread == 0) {
        thread = g_thMain;
    } else if (thread == (OSThread*)-1) {
        thread = OSGetCurrentThread();
    }
    return OSIsThreadTerminated(thread) ? TRUE : FALSE;
}

// Poll for termination with a ten-millisecond delay between checks. The second argument is unused.
BOOL THREAD_waitexit(OSThread* thread, int) {
    while (!THREAD_testexit(thread)) {
        THREAD_yield(10);
    }
    return TRUE;
}
