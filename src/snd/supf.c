// Both SN maps place the one-shot PCM unpacker in supf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame of the one-shot PCM source.
unsigned int SFILTER_unpackfgetframe(void *state) {
    return ((PCMUNPACKFSTATE *)state)->frame;
}

// Sets up one-shot PCM playback and publishes its frame query.
void SFILTER_unpackfinit(void *state, UNPACKINITPARAMS *params) {
    PCMUNPACKFSTATE *unpack = (PCMUNPACKFSTATE *)state;
    unpack->link.filter = SFILTER_unpackf;
    unpack->samples = (const short *)params->samples;
    unpack->frame = 0;
    unpack->frames = params->frames;
    unpack->unpack = params->unpack;
    params->getFrame = SFILTER_unpackfgetframe;
    unpack->link.restore = 0;
}
