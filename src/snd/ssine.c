// Both SN maps place the integer sine and its table in ssine.o. Its following unit remains provisional.
#include "snd/cmn/sndcmn.h"

extern unsigned short sndsintbl[257];

// Looks up a signed sine for a 10-bit turn, reflecting the quarter-wave table at each edge.
int iSNDsin(int angle) {
    int quadrant = (angle >> 8) & 3;
    int index = angle & 0xFF;
    if (quadrant == 0) {
        return sndsintbl[index];
    }
    if (quadrant == 1) {
        return sndsintbl[256 - index];
    }
    if (quadrant == 2) {
        return -sndsintbl[index];
    }
    return -sndsintbl[256 - index];
}
