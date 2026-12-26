#include "font.h"

// Lets the active driver prepare a font before it is used.
extern "C" FONT* FONT_create(FONT* font) {
    if (FONTcurrentdriver->createfont) {
        FONTcurrentdriver->createfont(font);
    }
    return font;
}

// Lets the active driver release the resources attached to a font.
extern "C" void FONT_destroy(FONT* font) {
    if (FONTcurrentdriver->destroyfont) {
        FONTcurrentdriver->destroyfont(font);
    }
}
