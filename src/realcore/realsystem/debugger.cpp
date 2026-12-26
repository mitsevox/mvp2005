#include "systemvars.h"

#include <dolphin/os.h>

// Invoke the SDK panic path when debug breaks have been enabled.
extern "C" void DEBUG_break() {
    if (gDebugBreakEnabled) {
        OSPanic("", 0, "");
    }
}
