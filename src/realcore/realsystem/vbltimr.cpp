// The functions that the timers call.
#include "inittmr.h"
#include "systemvars.h"

// Advances the variable timer and services its registered callbacks in slot order.
void ttDoVTimerMsg() {
    ++lbl_806EEAD4;
    for (int i = 0; i < 8; ++i) {
        if (gVTimerCallbacks[i]) {
            gVTimerCallbacks[i]();
        }
    }
}
