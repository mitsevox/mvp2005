// Both SN maps place this routine in validadr.cpp. The neighboring routines
// at 0x80400E84 and 0x80400EF8 have provisional file ownership.
#include <dolphin/types.h>

// Accept addresses inside the cached, uncached and special memory windows.
extern "C" BOOL MEMSYS_validaddress(const void* address, int, int) {
    u32 value = (u32)address;
    BOOL valid = FALSE;
    if ((value >= 0x80003100 && value <= 0x82FFFFFF) ||
        (value >= 0xC0003100 && value <= 0xC2FFFFFF) ||
        (value >= 0xE0000000 && value <= 0xE0004000) ||
        (value >= 0xC8000000 && value <= 0xC8083FFF) ||
        (value >= 0x7E000000 && value <= 0x7FFFFFFF)) {
        valid = TRUE;
    }
    return valid;
}
