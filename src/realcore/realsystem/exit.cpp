#include "realsystem.h"

#include <stdlib.h>

// The functions to call when the program ends.
extern "C" void (*gExitCallbacks[64])() = {0};

// Runs the registered exit callbacks in reverse slot order and clears their slots.
extern "C" void REAL_runexitcallbacks() {
    for (int i = 63; i >= 0; --i) {
        if (gExitCallbacks[i]) {
            gExitCallbacks[i]();
        }
        gExitCallbacks[i] = 0;
    }
}

// Runs the cleanup callbacks before terminating with status zero.
extern "C" void REAL_exit() {
    REAL_runexitcallbacks();
    exit(0);
}

// Registers a callback once, using the first available slot.
extern "C" void REAL_addexit(void (*callback)()) {
    for (int i = 0; i < 64; ++i) {
        if (gExitCallbacks[i] == callback) {
            return;
        }
    }
    for (int i = 0; i < 64; ++i) {
        if (!gExitCallbacks[i]) {
            gExitCallbacks[i] = callback;
            break;
        }
    }
}

// Removes the first slot containing this callback.
extern "C" void REAL_removeexit(void (*callback)()) {
    for (int i = 0; i < 64; ++i) {
        if (gExitCallbacks[i] == callback) {
            gExitCallbacks[i] = 0;
            break;
        }
    }
}
