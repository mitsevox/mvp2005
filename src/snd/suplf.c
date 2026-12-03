// Both SN maps place the looping PCM unpacker in suplf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame within the looping PCM source.
unsigned int SFILTER_unpacklfgetframe(void *state) {
    return ((PCMUNPACKLFSTATE *)state)->frame;
}

// Fills the mixer block across the inclusive loop end and resumes from the loop start.
int SFILTER_unpacklf(void *state, int count, void *, void *output, int) {
    PCMUNPACKLFSTATE *unpack = (PCMUNPACKLFSTATE *)state;
    float *dest = (float *)output;
    if (count > 0) {
        do {
            unsigned int loopEnd = unpack->loopEnd;
            unsigned int frame = unpack->frame;
            int available = loopEnd - frame + 1;
            if (count < available) {
                available = count;
            }
            if (unpack->unpack) {
                const unsigned char *samples = (const unsigned char *)unpack->samples;
                lbl_806AA2D4.decode16(available, (const short *)(samples + (frame << 1)), dest);
            }
            dest += available;
            unpack->frame += available;
            count -= available;
            if (unpack->frame > unpack->loopEnd) {
                unpack->frame = unpack->loopStart;
            }
        } while (count > 0);
    }
    return 1;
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
