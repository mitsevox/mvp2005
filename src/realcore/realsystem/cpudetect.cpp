#include "realsystem.h"

#include <dolphin/os.h>
#include <string.h>

// The processor's clock and name.
CPUInfo lbl_806B96C0;

// Records the processor's clock and name, and returns the clock.
extern "C" unsigned int CPU_detect() {
    unsigned int clock = OS_CORE_CLOCK;
    lbl_806B96C0.clock = clock;
    strcpy(lbl_806B96C0.name, "Gekko PowerPC");
    return clock;
}
