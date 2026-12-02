// Both SN maps place the packetized EA XA unpacker in supxapf.o.
#include "snd/cmn/sndunpack.h"

// Releases the decoder held by the EA XA packet stream.
void SFILTER_unpackxapfrestore(void *state) {
    XAUNPACKPFSTATE *unpack = (XAUNPACKPFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CEAXABLKDecf::operator delete(unpack->decoder);
    }
}
