// Both SN maps place the one-shot EA XA unpacker in supxaf.o.
#include "snd/cmn/sndunpack.h"
#include <string.h>

// Includes silence in the final XA block's returned sample count.
int SFILTER_unpackxaf(void *state, int count, void *, void *output, int) {
    XAUNPACKFSTATE *unpack = (XAUNPACKFSTATE *)state;
    float *dest = (float *)output;
    if (unpack->frame >= unpack->frames) {
        return -1;
    }
    int decoded = unpack->decoder->Decode(&dest, count);
    unpack->frame += decoded;
    dest += decoded;
    if (decoded < count) {
        count -= decoded;
        decoded += count;
        memset(dest, 0, count * sizeof(*dest));
    }
    return decoded;
}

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

// Starts a decoder on a complete XA sample and publishes the one-shot frame query.
void SFILTER_unpackxafinit(void *state, UNPACKINITPARAMS *params) {
    XAUNPACKFSTATE *unpack = (XAUNPACKFSTATE *)state;
    unpack->link.filter = SFILTER_unpackxaf;
    unpack->link.restore = SFILTER_unpackxafrestore;
    unpack->samples = params->samples;
    unpack->frames = params->frames;
    unpack->frame = 0;
    unpack->decoder = new Snd::CEAXABLKDecf;
    params->getFrame = SFILTER_unpackgetframexaf;
    unpack->decoder->Feed(unpack->samples, unpack->frames * 4, unpack->frames);
}
