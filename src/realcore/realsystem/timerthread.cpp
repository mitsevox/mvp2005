#include "realcore/realsystem/timerthread.h"

#include <dolphin/os/OSMessage.h>

extern int TimesInited;
extern OSMessageQueue TimerThreadMsgQ;

void ttDoTimerMsg();
void ttDoVTimerMsg();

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
