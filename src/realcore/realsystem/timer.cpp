#include "realsystem.h"

extern "C" {
extern volatile unsigned int lbl_806EEAE0;
extern unsigned int lbl_806EEAF4;
}

// Reads the counter advanced by the periodic timer alarm.
extern "C" unsigned int TIMER_getticks() {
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
