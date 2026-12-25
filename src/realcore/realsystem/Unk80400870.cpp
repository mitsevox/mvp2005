// The device flag setter precedes the provisional printstr.cpp head.
#include "printstr.h"

// Updates the selected device flag without changing the other flag bits.
void PRINT_setdeviceflag(int device, int enabled) {
    gPrintDevices[device].enabled = enabled;
}
