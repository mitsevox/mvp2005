// The surrounding RealSystem units are identified, but this object's ownership is unresolved.
#include "inittmr.h"

// Releases the first regular-timer slot registered for this callback.
extern "C" void TIMER_removecallback(void (*callback)()) {
    for (int i = 0; i < 8; ++i) {
        if (lbl_8062EE40[i] == callback) {
            lbl_8062EE40[i] = 0;
            return;
        }
    }
}
