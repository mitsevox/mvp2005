// The SN maps place the state setters in printstr.cpp. The earlier routines
// use their tables and call the setters, with the object head still provisional.
#include "printstr.h"

#include <stdio.h>

extern PRINTCHANNEL lbl_8062EC20[64];
extern PRINTDEVICE lbl_8062EE60[8];
extern int lbl_806EEAC8;
extern "C" void fn_80400870(int device, int enabled);

// Channel 0 selects every channel, and channel 1 selects the configured set.
void PRINT_setchannels(int channel, int enabled) {
    if (channel == 0) {
        for (int i = 0; i < 64; ++i)
            lbl_8062EC20[i].enabled = enabled != 0;
    } else if (channel == 1) {
        for (int i = 0; i < 64; ++i) {
            if (lbl_8062EC20[i].configured)
                lbl_8062EC20[i].enabled = enabled != 0;
        }
    } else {
        lbl_8062EC20[channel].enabled = enabled != 0;
    }
}

// Clears unused entries and enables the default channel and print console once.
void PRINT_init() {
    if (!lbl_806EEAC8) {
        lbl_806EEAC8 = 1;
        for (int i = 0; i < 8; ++i)
            lbl_8062EE60[i].enabled = 0;
        for (int i = 0; i < 64; ++i)
            lbl_8062EC20[i].enabled = 0;
        for (int i = 4; i < 8; ++i) {
            lbl_8062EE60[i].name = 0;
            lbl_8062EE60[i].print = 0;
        }
        for (int i = 14; i < 64; ++i) {
            lbl_8062EC20[i].name = 0;
            lbl_8062EC20[i].configured = 0;
        }
        PRINT_setchannelstate(2, 1);
        PRINT_setdevicestate(1, 1);
    }
}

// Formats enabled messages once for all active output devices.
void PRINT_vprintf(int channel, const char* format, va_list args) {
    if (!lbl_806EEAC8)
        PRINT_init();
    if (lbl_8062EC20[channel].enabled) {
        char message[8192];
        vsprintf(message, format, args);
        for (int i = 0; i < 8; ++i) {
            if (lbl_8062EE60[i].enabled && lbl_8062EE60[i].print)
                lbl_8062EE60[i].print(channel, message);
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
    if (lbl_8062EE60[device].print) {
        if (!lbl_806EEAC8)
            PRINT_init();
        fn_80400870(device, enabled);
    }
}

// Updates the channel gates after the diagnostic tables are ready.
void PRINT_setchannelstate(int channel, int enabled) {
    if (!lbl_806EEAC8)
        PRINT_init();
    PRINT_setchannels(channel, enabled);
}
