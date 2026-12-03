#include "snd/cmn/sndcmn.h"

// Checks for a patch after validating the bank handle.
extern "C" int SNDbankpatpresent(int bhandle, int patnum) {
    if (SNDBANKI_valid(bhandle) >= 0) {
        return SNDBANKI_getppatch(sndgs.banklist[bhandle].phdr, patnum) != 0;
    }
    return SNDERR_INV_PARAM;
}
