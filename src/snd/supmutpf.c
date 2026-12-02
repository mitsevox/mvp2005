// Both SN maps place the packetized MT unpacker in supmutpf.o.
#include "snd/cmn/sndunpack.h"

// Releases the decoder held by the MT packet stream.
void SFILTER_unpackmtpfrestore(void *state) {
    MTUNPACKPFSTATE *unpack = (MTUNPACKPFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}
