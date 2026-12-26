#ifndef REALCORE_REALSYSTEM_PRINTSTR_H
#define REALCORE_REALSYSTEM_PRINTSTR_H

#include <stdarg.h>

// Retail print channels have a name and two observed flags in their second word.
struct PRINTCHANNEL {
    const char* name;
    unsigned int enabled : 1;
    unsigned int configured : 1;
    unsigned int : 30;
};

// Retail print devices have a name, a message callback and an enable flag.
struct PRINTDEVICE {
    const char* name;
    void (*print)(int channel, const char* message);
    unsigned int enabled : 1;
    unsigned int : 31;
};

extern PRINTDEVICE PRINTdevicelist[8];

extern "C" {
void PRINT_setdeviceflag(int device, int enabled);
void PRINT_setchannels(int channel, int enabled);
void PRINT_init();
void PRINT_vstring(int channel, const char* format, va_list args);
void PRINT_string(int channel, const char* format, ...);
void PRINT_setdevicestate(int device, int enabled);
void PRINT_setchannelstate(int channel, int enabled);
void PRINT_osreport(int channel, const char* message);
}

#endif
