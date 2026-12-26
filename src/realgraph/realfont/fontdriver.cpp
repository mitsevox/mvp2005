#include "font.h"
#include "realcore/realmem.h"

// Sets the driver used by subsequent font operations.
extern "C" void FONT_installdriver(FONTDRIVER* driver) {
    FONTcurrentdriver = driver;
}

// Installs the caller's declared prefix of the font driver extension table.
extern "C" void FONT_installdriverextensions(const FONTDRIVEREXT* extensions) {
    MEM_copy(&FONTcurrentdriverext, extensions, extensions->size);
}
