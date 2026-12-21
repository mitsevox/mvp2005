#ifndef TIMERTHREAD_H
#define TIMERTHREAD_H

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
