#include "realsystem.h"

extern "C" {
extern unsigned int lbl_806EEAF0;
extern int lbl_806EEADC;
}

// Sets the deadline to the current tick plus the requested delay.
extern "C" void TIMER_setdeadline(unsigned int delay) {
    lbl_806EEAF0 = TIMER_getticks() + delay;
}

// Services pending timer callbacks while yielding until the deadline.
extern "C" int TIMER_waitdeadline() {
    while (!TIMER_deadlinepassed()) {
        SYNCTASK_run(0);
        THREAD_yield(0);
    }
    return 0;
}

// Tests whether the current tick has reached the deadline, including across wraparound.
extern "C" int TIMER_deadlinepassed() {
    return (int)(TIMER_getticks() - lbl_806EEAF0) >= 0;
}

// Returns the configured frequency of the regular timer.
extern "C" int TIMER_getfrequency() {
    return lbl_806EEADC;
}
