#include "realsystem.h"

#include <dolphin/os.h>
#include <string.h>

extern "C" CPUInfo lbl_806B96C0;

// Records the core clock and processor name, and returns the clock.
extern "C" unsigned int CPU_detect() {
    unsigned int clock = OS_CORE_CLOCK;
    lbl_806B96C0.unknown00 = 0;
    lbl_806B96C0.clock = clock;
    strcpy(lbl_806B96C0.name, "Gekko PowerPC");
    return clock;
}
