// Both SN maps place the looping MT unpacker in supmutlf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame within the looping MT source.
unsigned int SFILTER_unpackgetframemtlf(void *state) {
    return ((MTUNPACKLFSTATE *)state)->frame;
}

// Releases the decoder allocated for a looping MT source.
void SFILTER_unpackmtlfrestore(void *state) {
    MTUNPACKLFSTATE *unpack = (MTUNPACKLFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}
