// Prints messages through the system.
#include "printstr.h"
#include "inittmr.h"

#include <dolphin/os.h>

// The console and debugger both send their already formatted text to OSReport.
void PRINT_osreport(int, const char* message) {
    OSReport("%s", message);
}

// Where printed messages can go.
PRINTDEVICE gPrintDevices[8] = {
    {"", 0, 0},
    {"print console", PRINT_osreport, 0},
    {"debugger", PRINT_osreport, 0},
};
