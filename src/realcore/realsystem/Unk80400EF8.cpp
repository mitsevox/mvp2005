// The candidate object begins with a timer callback. The diagnostic callback
// after it is identified by the two named print-device records.
#include "printstr.h"

#include <dolphin/os.h>

#include "inittmr.h"

extern unsigned int lbl_806EEAD4;
extern void (*lbl_8062EE20[8])();

// Advances the variable timer and services its registered callbacks in slot order.
void ttDoVTimerMsg() {
    ++lbl_806EEAD4;
    for (int i = 0; i < 8; ++i) {
        if (lbl_8062EE20[i]) {
            lbl_8062EE20[i]();
        }
    }
}

// The console and debugger both send their already formatted text to OSReport.
void PRINT_osreport(int, const char* message) {
    OSReport("%s", message);
}
