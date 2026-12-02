/* FIFA and UEFA place these speech initialization and rate routines in spchinit.o. */
#include "spch.h"

/* An empty channel has no previous speech event or consecutive repeats. */
void iSPCH_InitInGame(void) {
    int i;
    for (i = 0; i < 8; i++) {
        lbl_8069B94C[i].repeats = 0;
        lbl_8069B94C[i].event.event = (unsigned short)-1;
    }
}

/* Report bytes per second for the selected speech encoding. */
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType compression) {
    int byteRate = sampleRate * sampleBits / 8;
    switch (compression) {
    case 0:
        break;
    case 1:
        byteRate /= 10;
        break;
    case 2:
        byteRate = byteRate * 2 / 7;
        break;
    }
    return byteRate;
}
