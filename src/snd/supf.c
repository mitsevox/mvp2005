// Both SN maps place the one-shot PCM unpacker in supf.o.
#include "snd/cmn/sndunpack.h"
#include <string.h>

// Reports the current frame of the one-shot PCM source.
unsigned int SFILTER_unpackfgetframe(void *state) {
    return ((PCMUNPACKFSTATE *)state)->frame;
}

// Completes the final PCM block with silence and signals exhaustion on the next request.
int SFILTER_unpackf(void *state, int count, void *, void *output, int) {
    PCMUNPACKFSTATE *unpack = (PCMUNPACKFSTATE *)state;
    unsigned int frame = unpack->frame;
    unsigned int frames = unpack->frames;
    float *dest = (float *)output;
    if (frame >= frames) {
        return -1;
    }

    unpack->frame = frame + count;
    if (unpack->frame < frames) {
        if (unpack->unpack) {
            const unsigned char *samples = (const unsigned char *)unpack->samples;
            lbl_806AA2D4.decode16(count, (const short *)(samples + (frame << 1)), dest);
        }
    } else {
        int available = frames - frame;
        if (unpack->unpack) {
            const unsigned char *samples = (const unsigned char *)unpack->samples;
            lbl_806AA2D4.decode16(available, (const short *)(samples + (frame << 1)), dest);
        }
        memset(dest + available, 0, (count - available) * sizeof(*dest));
    }
    return 1;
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
