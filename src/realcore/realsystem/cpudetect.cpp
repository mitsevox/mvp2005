#include "realsystem.h"

#include <dolphin/os.h>
#include <string.h>

extern "C" CPUInfo lbl_806B96C0;

// Records the processor identification, core clock and display name.
extern "C" void CPU_detect() {
    unsigned int clock = OS_CORE_CLOCK;
    lbl_806B96C0.processor = 0;
    lbl_806B96C0.clock = clock;
    strcpy(lbl_806B96C0.name, "Gekko PowerPC");
}
