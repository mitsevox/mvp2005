#ifndef TIMERTHREAD_H
#define TIMERTHREAD_H

#include "dolphin/os/OSThread.h"

// Worker control record followed by the timer queue's downward-growing stack.
struct TimerWorker {
    OSThread thread;
    unsigned char stack[4096];
};

// Commands carried by the timer worker's SDK message queue.
enum TIMERMSG {
    TIMERMSG_TIMER = 0,
    TIMERMSG_VTIMER = 1,
    TIMERMSG_QUIT = 2
};

void ttInit();
void ttKill();
void ttMsg(TIMERMSG message);

#endif
