// Both SN maps place the looping PCM unpacker in suplf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame within the looping PCM source.
unsigned int SFILTER_unpacklfgetframe(void *state) {
    return ((PCMUNPACKLFSTATE *)state)->frame;
}

// Sets the loop limits and publishes the PCM frame query.
void SFILTER_unpacklfinit(void *state, UNPACKINITPARAMS *params) {
    PCMUNPACKLFSTATE *unpack = (PCMUNPACKLFSTATE *)state;
    unpack->link.filter = SFILTER_unpacklf;
    unpack->samples = (const short *)params->samples;
    unpack->frame = 0;
    unpack->loopStart = params->loopStart;
    unpack->loopEnd = params->loopEnd;
    unpack->unpack = params->unpack;
    params->getFrame = SFILTER_unpacklfgetframe;
}
