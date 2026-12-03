// The FIFA and UEFA maps place the diagnostic in abortmsg.cpp.
// The following retail function at 0x80400498 has unresolved ownership.
#include "realcore/realsystem/realsystem.h"

#include <stdarg.h>
#include <stdio.h>

#include "printstr.h"

extern void (*lbl_806EEAEC)(const char* format, ...);
extern const char* lbl_806EEAC0;
extern int lbl_806EEAC4;

// Sends a formatted abort diagnostic through the installed RealCore handler.
void REAL_abortmessage(const char* format, ...) {
    va_list args;
    char message[512];
    if (format) {
        va_start(args, format);
        vsprintf(message, format, args);
        va_end(args);
    } else {
        message[0] = 0;
    }
    lbl_806EEAEC("%s", message);
}

// Prints a fatal error and any recorded source location before leaving RealSystem.
extern "C" void SYSTEM_abortmessage(const char* format, ...) {
    va_list args;
    char message[512];
    if (format) {
        va_start(args, format);
        vsprintf(message, format, args);
        va_end(args);
    } else {
        message[0] = 0;
    }
    PRINT_printf(2, "ERROR: %s", message);
    if (lbl_806EEAC0) {
        PRINT_printf(2, "FILE %s LINE %d\n", lbl_806EEAC0, lbl_806EEAC4);
    }
    REAL_exit();
}
