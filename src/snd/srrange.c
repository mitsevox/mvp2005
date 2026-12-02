// Both SN maps place the range helper in srrange.o. The adjacent target files remain provisional.
#include "snd/cmn/sndcmn.h"

// Scales a centered 15-bit draw by an amplitude clamped to the supported range.
int randrange(int range) {
    if (range > 0x10000) {
        range = 0x10000;
    } else if (range < 0) {
        range = 0;
    }
    int sample = (int)(iSNDrandom() & 0x7FFF) - 0x4000;
    return (sample * range) >> 14;
}
