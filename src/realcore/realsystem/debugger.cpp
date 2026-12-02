// Both SN maps place DEBUG_break in debugger.cpp. The surrounding routines at
// 0x80400560 and 0x8040061C have provisional file ownership.
#include <dolphin/os.h>

extern int gDebugBreakEnabled;

// Invoke the SDK panic path when debug breaks have been enabled.
extern "C" void DEBUG_break() {
    if (gDebugBreakEnabled) {
        OSPanic("", 0, "");
    }
}
