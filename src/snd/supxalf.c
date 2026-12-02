// Both SN maps place the looping EA XA unpacker in supxalf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame within the looping EA XA source.
unsigned int SFILTER_unpackgetframexalf(void *state) {
    return ((XAUNPACKLFSTATE *)state)->frame;
}

// Releases the decoder allocated for a looping EA XA source.
void SFILTER_unpackxalfrestore(void *state) {
    XAUNPACKLFSTATE *unpack = (XAUNPACKLFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CEAXABLKDecf::operator delete(unpack->decoder);
    }
}
