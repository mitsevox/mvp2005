// Both SN maps place the one-shot EA XA unpacker in supxaf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame of the one-shot EA XA source.
unsigned int SFILTER_unpackgetframexaf(void *state) {
    return ((XAUNPACKFSTATE *)state)->frame;
}

// Releases the decoder allocated for a one-shot EA XA source.
void SFILTER_unpackxafrestore(void *state) {
    XAUNPACKFSTATE *unpack = (XAUNPACKFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CEAXABLKDecf::operator delete(unpack->decoder);
    }
}
