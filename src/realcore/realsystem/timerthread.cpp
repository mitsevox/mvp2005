#include "realcore/realsystem/timerthread.h"

#include <dolphin/os/OSMessage.h>

extern int TimesInited;
extern OSMessageQueue TimerThreadMsgQ;

extern TimerWorker lbl_806B83A8;
extern void* lbl_806B8328[32];

void* TimerThreadFunc(void*);
void ttDoTimerMsg();
void ttDoVTimerMsg();

// Starts the timer worker for the first caller; later callers share it.
void ttInit() {
    if (TimesInited == 0) {
        OSCreateThread(&lbl_806B83A8.thread, TimerThreadFunc, 0,
                       lbl_806B83A8.stack + sizeof(lbl_806B83A8.stack),
                       sizeof(lbl_806B83A8.stack), 4, OS_THREAD_ATTR_DETACH);
        OSInitMessageQueue(&TimerThreadMsgQ, lbl_806B8328, 32);
        OSResumeThread(&lbl_806B83A8.thread);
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
