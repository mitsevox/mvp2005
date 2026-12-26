// Prints messages on channels that can be turned on and off, to devices that can be too.
#include "printstr.h"

#include <stdio.h>

// The channels a message can be printed on. PRINT_init clears the names from the fifteenth on, so
// "eagl" and "capture" are lost at the start.
PRINTCHANNEL gPrintChannels[64] = {
    {"all", 1, 1},
    {"real", 0, 1},
    {"alert", 1, 1},
    {"general", 0, 1},
    {"memory", 0, 1},
    {"connection", 0, 1},
    {"graphics", 0, 1},
    {"file", 0, 1},
    {"input", 0, 1},
    {"system", 0, 1},
    {"3d", 0, 1},
    {"font", 0, 1},
    {"codec", 0, 1},
    {"math", 0, 1},
    {"eagl", 0, 1},
    {"capture", 0, 1},
};

extern int lbl_806EEAC8;

// Updates the selected device flag without changing the other flag bits.
void PRINT_setdeviceflag(int device, int enabled) {
    gPrintDevices[device].enabled = enabled;
}

// Channel 0 selects every channel, and channel 1 selects the configured set.
void PRINT_setchannels(int channel, int enabled) {
    if (channel == 0) {
        for (int i = 0; i < 64; ++i)
            gPrintChannels[i].enabled = enabled != 0;
    } else if (channel == 1) {
        for (int i = 0; i < 64; ++i) {
            if (gPrintChannels[i].configured)
                gPrintChannels[i].enabled = enabled != 0;
        }
    } else {
        gPrintChannels[channel].enabled = enabled != 0;
    }
}

// Clears unused entries and enables the default channel and print console once.
void PRINT_init() {
    if (!lbl_806EEAC8) {
        lbl_806EEAC8 = 1;
        for (int i = 0; i < 8; ++i)
            gPrintDevices[i].enabled = 0;
        for (int i = 0; i < 64; ++i)
            gPrintChannels[i].enabled = 0;
        for (int i = 4; i < 8; ++i) {
            gPrintDevices[i].name = 0;
            gPrintDevices[i].print = 0;
        }
        for (int i = 14; i < 64; ++i) {
            gPrintChannels[i].name = 0;
            gPrintChannels[i].configured = 0;
        }
        PRINT_setchannelstate(2, 1);
        PRINT_setdevicestate(1, 1);
    }
}

// Formats enabled messages once for all active output devices.
void PRINT_vprintf(int channel, const char* format, va_list args) {
    if (!lbl_806EEAC8)
        PRINT_init();
    if (gPrintChannels[channel].enabled) {
        char message[8192];
        vsprintf(message, format, args);
        for (int i = 0; i < 8; ++i) {
            if (gPrintDevices[i].enabled && gPrintDevices[i].print)
                gPrintDevices[i].print(channel, message);
        }
    }
}

// Sends a variadic format request through the channel's diagnostic output.
void PRINT_printf(int channel, const char* format, ...) {
    va_list args;
    va_start(args, format);
    PRINT_vprintf(channel, format, args);
    va_end(args);
}

// Enables or disables a device with an installed print callback.
void PRINT_setdevicestate(int device, int enabled) {
    if (gPrintDevices[device].print) {
        if (!lbl_806EEAC8)
            PRINT_init();
        PRINT_setdeviceflag(device, enabled);
    }
}

// Updates the channel gates after the diagnostic tables are ready.
void PRINT_setchannelstate(int channel, int enabled) {
    if (!lbl_806EEAC8)
        PRINT_init();
    PRINT_setchannels(channel, enabled);
}
