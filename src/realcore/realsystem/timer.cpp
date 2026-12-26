// The regular timer's count, and waiting for it.
#include "realsystem.h"
#include "systemvars.h"

static unsigned int sDeadline = 0;
static unsigned int sLastTick = 0; // The tick of the last TIMER_elapsedticks call.

// Reads the counter advanced by the periodic timer alarm.
extern "C" int TIMER_gettick() {
    return ticks;
}

// Returns the unsigned tick difference since the previous call and updates the saved counter.
extern "C" unsigned int TIMER_elapsedticks() {
    unsigned int previous = sLastTick;
    unsigned int current = TIMER_gettick();
    unsigned int elapsed = current - previous;
    sLastTick = current;
    return elapsed;
}

// Sets the deadline to the current tick plus the requested delay.
extern "C" void TIMER_setdeadline(unsigned int delay) {
    sDeadline = TIMER_gettick() + delay;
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
    return (int)(TIMER_gettick() - sDeadline) >= 0;
}

// Returns the configured frequency of the regular timer.
extern "C" int TIMER_getfrequency() {
    return TIMERhz;
}
