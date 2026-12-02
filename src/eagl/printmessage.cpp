// libeaglSNz.a(printmessage.o) in the FIFA 2005 and UEFA CL 04-05 SN maps.
#include "eagl/printmessage.h"

extern "C" {
#include "libc/newlib_stdio.h"
}

namespace EAGL {

// Overrides the destination of enabled diagnostics.
int (*gPrintMessageCallback)(const char*, va_list) = 0;

// Messages at higher levels are suppressed.
int gPrintVerboseness = 2;

// Routes enabled diagnostics through the installed callback or stdout.
int PrintMessage(int verbosity, const char* format, ...) {
    int result = 0;
    if (verbosity <= gPrintVerboseness) {
        va_list args;
        va_start(args, format);
        if (gPrintMessageCallback) {
            result = gPrintMessageCallback(format, args);
        } else {
            result = vfprintf(_stdout_r(_REENT), format, args);
        }
        va_end(args);
    }
    return result;
}

} // namespace EAGL
