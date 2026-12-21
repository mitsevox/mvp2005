// printmessage.cpp: libeaglSNz.a(printmessage.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file
// name is theirs. EAGL's diagnostics: errors and notes for the game's programmers.
#include "eagl/printmessage.h"
#include <stdio.h>

namespace EAGL {

// Where messages go instead of the console, when a game sets it.
static int (*gPrintCallback)(const char* format, va_list args) = 0;
// Messages with a higher verbosity than this are not printed.
int gPrintVerboseness = 2;

// Prints a message if its verbosity is low enough, and returns how many characters were printed.
int PrintMessage(int verbosity, const char* format, ...) {
    int printed = 0;
    if (verbosity <= gPrintVerboseness) {
        va_list args;
        va_start(args, format);
        if (gPrintCallback != 0)
            printed = gPrintCallback(format, args);
        else
            printed = vfprintf(stdout, format, args);
        va_end(args);
    }
    return printed;
}

// Sets the highest verbosity PrintMessage prints; the game silences EAGL with -1.
void SetPrintMessageVerbosity(int verbosity) {
    gPrintVerboseness = verbosity;
}

} // namespace EAGL
