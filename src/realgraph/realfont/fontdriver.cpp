// The SN maps place the two driver installers together at this address.
// The next target function is outside the candidate fontdriver.cpp extent.
#include "font.h"
#include "realcore/realmem.h"

// Sets the driver used by subsequent font operations.
extern "C" void FONT_installdriver(FontDriver* driver) {
    FONTcurrentdriver = driver;
}

// Installs the caller's declared prefix of the font driver extension table.
extern "C" void FONT_installdriverextensions(const FontDriverExtensions* extensions) {
    MEM_copy(&FONTcurrentdriverext, extensions, extensions->size);
}
