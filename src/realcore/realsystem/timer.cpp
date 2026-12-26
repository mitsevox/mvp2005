// The regular timer's count, and waiting for it.
#include "realsystem.h"
#include "systemvars.h"

extern "C" {
extern unsigned int lbl_806EEAF0;
extern unsigned int lbl_806EEAF4;
}

// Reads the counter advanced by the periodic timer alarm.
extern "C" int TIMER_getticks() {
    return lbl_806EEAE0;
}

// Returns the unsigned tick difference since the previous call and updates the saved counter.
extern "C" unsigned int TIMER_elapsedticks() {
    unsigned int previous = lbl_806EEAF4;
    unsigned int current = TIMER_getticks();
    unsigned int elapsed = current - previous;
    lbl_806EEAF4 = current;
    return elapsed;
}

// Sets the deadline to the current tick plus the requested delay.
extern "C" void TIMER_setdeadline(unsigned int delay) {
    lbl_806EEAF0 = TIMER_getticks() + delay;
}

// Services pending timer callbacks while yielding until the deadline.
extern "C" void TIMER_waitdeadline() {
    while (!TIMER_deadlinepassed()) {
        SYNCTASK_run(0);
        THREAD_yield(0);
    }
}

// Tests the signed tick delta, so deadlines are ordered within half the counter range.
extern "C" int TIMER_deadlinepassed() {
    return (int)(TIMER_getticks() - lbl_806EEAF0) >= 0;
}

// Returns the configured frequency of the regular timer.
extern "C" int TIMER_getfrequency() {
    return lbl_806EEADC;
}
