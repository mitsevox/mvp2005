// The SN maps place both lifecycle functions in fontinit.cpp. The
// neighboring objects' boundaries remain provisional.
#include "font.h"

extern "C" void REAL_addexit(void (*callback)());
extern "C" void REAL_removeexit(void (*callback)());

// Releases the standard font and unregisters its shutdown callback.
extern "C" void FONT_restore() {
    if (FONTstand) {
        FONT_destroy(FONTstand);
        FONTstand = 0;
        REAL_removeexit(FONT_restore);
    }
}

// Registers the standard font the first time the font system is initialized.
extern "C" void FONT_init() {
    if (!FONTstand) {
        FONTstand = FONT_create((FONT*)FONTstandfile);
        REAL_addexit(FONT_restore);
    }
}
