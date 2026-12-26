#include "inittmr.h"

// Releases the first regular-timer slot registered for this callback.
extern "C" void TIMER_removecallback(void (*callback)()) {
    for (int i = 0; i < 8; ++i) {
        if (tmrsub[i] == callback) {
            tmrsub[i] = 0;
            return;
        }
    }
}
