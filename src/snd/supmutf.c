// Both SN maps place the one-shot MT unpacker in supmutf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame of the one-shot MT source.
unsigned int SFILTER_unpackgetframemtf(void *state) {
    return ((MTUNPACKFSTATE *)state)->frame;
}

// Releases the decoder allocated for a one-shot MT source.
void SFILTER_unpackmtfrestore(void *state) {
    MTUNPACKFSTATE *unpack = (MTUNPACKFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}
