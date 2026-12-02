// The FIFA and UEFA maps place the diagnostic in abortmsg.cpp.
// The following retail function at 0x80400498 has unresolved ownership.
#include "realcore/realsystem/realsystem.h"

#include <stdarg.h>
#include <stdio.h>

extern void (*lbl_806EEAEC)(const char* format, ...);

// Sends a formatted abort diagnostic through the installed RealCore handler.
void REAL_abortmessage(const char* format, ...) {
    char message[512];
    if (format) {
        va_list args;
        va_start(args, format);
        vsprintf(message, format, args);
        va_end(args);
    } else {
        message[0] = 0;
    }
    lbl_806EEAEC("%s", message);
}
