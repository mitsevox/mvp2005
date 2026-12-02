// Both SN maps place the looping MT unpacker in supmutlf.o.
#include "snd/cmn/sndunpack.h"

// Reports the current frame within the looping MT source.
unsigned int SFILTER_unpackgetframemtlf(void *state) {
    return ((MTUNPACKLFSTATE *)state)->frame;
}

// Reloads the loop segment when the current MT block cannot supply enough samples.
int SFILTER_unpackmtlf(void *state, int count, void *, void *output, int) {
    MTUNPACKLFSTATE *unpack = (MTUNPACKLFSTATE *)state;
    float *dest = (float *)output;
    if (count > 0) {
        do {
            int decoded = unpack->decoder->Decode(&dest, count);
            dest += decoded;
            count -= decoded;
            unpack->frame += decoded;
            if (decoded < count) {
                unpack->frame = unpack->loopStart;
                Snd::MTFSTATE restart;
                restart.bufferedFrames = 0;
                restart.bits = 0;
                restart.resetHeader = 1;
                unpack->decoder->SetState(&restart, 0);
                int frames = unpack->loopEnd - unpack->loopStart + 1;
                unpack->decoder->Feed(unpack->loopSamples, frames * 4, frames);
            }
        } while (count > 0);
    }
    return 1;
}

// Releases the decoder allocated for a looping MT source.
void SFILTER_unpackmtlfrestore(void *state) {
    MTUNPACKLFSTATE *unpack = (MTUNPACKLFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CMTBLKDecf::operator delete(unpack->decoder);
    }
}

// Feeds the introduction up to loop start before playback switches to the loop data.
void SFILTER_unpackmtlfinit(void *state, UNPACKINITPARAMS *params) {
    MTUNPACKLFSTATE *unpack = (MTUNPACKLFSTATE *)state;
    unpack->link.filter = SFILTER_unpackmtlf;
    unpack->link.restore = SFILTER_unpackmtlfrestore;
    unpack->loopSamples = params->loopSamples;
    unpack->frame = 0;
    unpack->loopStart = params->loopStart;
    unpack->loopEnd = params->loopEnd;
    unpack->decoder = new Snd::CMTBLKDecf;
    Snd::MTFSTATE initial;
    initial = unpack->decoder->GetState();
    initial.resetHeader = 1;
    unpack->decoder->SetState(&initial, 0);
    unpack->decoder->Feed(params->samples, unpack->loopStart * 4, unpack->loopStart);
    params->getFrame = SFILTER_unpackgetframemtlf;
}
