// The candidate object begins with a timer callback. The diagnostic callback
// after it is identified by the two named print-device records.
#include "printstr.h"

#include <dolphin/os.h>

// The console and debugger both send their already formatted text to OSReport.
void PRINT_osreport(int, const char* message) {
    OSReport("%s", message);
}
