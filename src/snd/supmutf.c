// Both SN maps place the one-shot MT unpacker in supmutf.o.
#include "snd/cmn/sndunpack.h"
#include <string.h>

// Reports the current frame of the one-shot MT source.
unsigned int SFILTER_unpackgetframemtf(void *state) {
    return ((MTUNPACKFSTATE *)state)->frame;
}

// Pads the final MT mixer block with silence and reports exhaustion after the last frame.
int SFILTER_unpackmtf(void *state, int count, void *, void *output, int) {
    MTUNPACKFSTATE *unpack = (MTUNPACKFSTATE *)state;
    float *dest = (float *)output;
    if (unpack->frame >= unpack->frames) {
        return -1;
    }
    int decoded = unpack->decoder->Decode(&dest, count);
    unpack->frame += decoded;
    dest += decoded;
    if (decoded < count) {
        count -= decoded;
        memset(dest, 0, count * sizeof(*dest));
    }
    return 1;
}

// Releases the decoder allocated for a one-shot MT source.
void SFILTER_unpackmtfrestore(void *state) {
    MTUNPACKFSTATE *unpack = (MTUNPACKFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}

// Primes a one-shot stream and selects the MT packet format before feeding its first data.
void SFILTER_unpackmtfinit(void *state, UNPACKINITPARAMS *params) {
    MTUNPACKFSTATE *unpack = (MTUNPACKFSTATE *)state;
    unpack->link.filter = SFILTER_unpackmtf;
    unpack->frames = params->frames;
    unpack->frame = 0;
    unpack->format = params->format;
    params->getFrame = SFILTER_unpackgetframemtf;
    unpack->link.restore = SFILTER_unpackmtfrestore;
    unpack->decoder = new Snd::CMTBLKDecf;
    Snd::MTFSTATE initial;
    initial = unpack->decoder->GetState();
    initial.resetHeader = 1;
    unpack->decoder->SetState(&initial, 0);
    if (unpack->format <= 2) {
        unpack->decoder->SetCodecVersion(0);
    } else {
        unpack->decoder->SetCodecVersion(1);
    }
    unpack->decoder->Feed(params->samples, unpack->frames * 4, unpack->frames);
}
