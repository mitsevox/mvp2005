// The candidate object begins with a timer callback. The diagnostic callback
// after it is identified by the two named print-device records.
#include "printstr.h"

#include <dolphin/os.h>

#include "inittmr.h"

extern unsigned int lbl_806EEAD4;

// The functions that the variable timer calls.
void (*gVTimerCallbacks[8])() = {0};

// The functions that the regular timer calls.
void (*gTimerCallbacks[8])() = {0};

// Advances the variable timer and services its registered callbacks in slot order.
void ttDoVTimerMsg() {
    ++lbl_806EEAD4;
    for (int i = 0; i < 8; ++i) {
        if (gVTimerCallbacks[i]) {
            gVTimerCallbacks[i]();
        }
    }
}

// The console and debugger both send their already formatted text to OSReport.
void PRINT_osreport(int, const char* message) {
    OSReport("%s", message);
}

// Where printed messages can go.
PRINTDEVICE gPrintDevices[8] = {
    {"", 0, 0},
    {"print console", PRINT_osreport, 0},
    {"debugger", PRINT_osreport, 0},
};
