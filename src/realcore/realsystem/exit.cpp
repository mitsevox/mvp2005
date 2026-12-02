#include "realsystem.h"

#include <stdlib.h>

extern "C" void (*lbl_8062EB20[64])();

// Runs the registered exit callbacks in reverse slot order and clears their slots.
extern "C" void REAL_runexitcallbacks() {
    for (int i = 63; i >= 0; --i) {
        if (lbl_8062EB20[i]) {
            lbl_8062EB20[i]();
        }
        lbl_8062EB20[i] = 0;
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
        if (lbl_8062EB20[i] == callback) {
            return;
        }
    }
    for (int i = 0; i < 64; ++i) {
        if (!lbl_8062EB20[i]) {
            lbl_8062EB20[i] = callback;
            return;
        }
    }
}

// Removes the first slot containing this callback.
extern "C" void REAL_removeexit(void (*callback)()) {
    int slot = 0;
    while (lbl_8062EB20[slot] != callback) {
        if (++slot >= 64) {
            return;
        }
    }
    lbl_8062EB20[slot] = 0;
}
