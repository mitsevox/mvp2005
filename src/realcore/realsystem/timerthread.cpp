#include "realcore/realsystem/timerthread.h"
#include "realcore/realsystem/inittmr.h"

#include <dolphin/os/OSMessage.h>
#include <dolphin/os/OSThread.h>

int TimesInited = 0;
OSMessageQueue TimerThreadMsgQ;
void* TimerThreadMsgData[32];
OSThread TimerThread;
unsigned char TimerThreadStack[4096];

void* TimerThreadFunc(void*);

// Starts the timer worker for the first caller; later callers share it.
void ttInit() {
    if (TimesInited == 0) {
        OSCreateThread(&TimerThread, TimerThreadFunc, 0, TimerThreadStack + sizeof(TimerThreadStack),
                       sizeof(TimerThreadStack), 4, OS_THREAD_ATTR_DETACH);
        OSInitMessageQueue(&TimerThreadMsgQ, TimerThreadMsgData, 32);
        OSResumeThread(&TimerThread);
    }
    ++TimesInited;
}

// Ask the worker to exit after the final user releases the timer service.
void ttKill() {
    if (--TimesInited == 0) {
        ttMsg(TIMERMSG_QUIT);
    }
}

// Post an event without blocking the sender.
void ttMsg(TIMERMSG message) {
    OSSendMessage(&TimerThreadMsgQ, (void*)message, 0);
}

// Dispatch timer work until the worker receives a quit command.
void* TimerThreadFunc(void*) {
    void* message = 0;
    while (message != (void*)TIMERMSG_QUIT) {
        OSReceiveMessage(&TimerThreadMsgQ, &message, 1);
        if (message == (void*)TIMERMSG_TIMER) {
            ttDoTimerMsg();
        } else if (message == (void*)TIMERMSG_VTIMER) {
            ttDoVTimerMsg();
        }
    }
    return 0;
}
