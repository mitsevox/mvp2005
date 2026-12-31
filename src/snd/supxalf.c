#include "snd/cmn/sndunpack.h"

// Preserves XA predictor history at the loop point so later passes restart cleanly.
int SFILTER_unpackxalf(void *state, int count, void *, void *output, int) {
    XAUNPACKLFSTATE *unpack = (XAUNPACKLFSTATE *)state;
    float *dest = (float *)output;
    int total = 0;
    int decoded;
    int leadFrames;  // frames in front of the loop: first its whole blocks, then those in the loop's first block
    if (unpack->format <= 2) {
        const int framesPerBlock = 28;
        const int bytesPerBlock = 15;
        if (!unpack->started) {
            leadFrames = (unpack->sampleLoopStart / framesPerBlock) * framesPerBlock;
            unpack->decoder->Feed(unpack->samples, leadFrames * 4, leadFrames);
            unpack->started = 1;
        }
        while (count != 0) {
            decoded = unpack->decoder->Decode(&dest, count);
            dest += decoded;
            total += decoded;
            unpack->frame += decoded;
            if (decoded < count) {
                count -= decoded;
                leadFrames = unpack->sampleLoopStart % framesPerBlock;
                unpack->frame = unpack->sampleLoopStart - leadFrames;
                int frames = unpack->sampleLoopEnd - unpack->frame + 1;
                unsigned char *block = unpack->samples + (unpack->frame / framesPerBlock) * bytesPerBlock;
                unpack->decoder->Feed(block, frames * 4, frames);
                Snd::XAFSTATE history;
                if (!unpack->savedLoopState) {
                    history = unpack->decoder->GetState();
                    unpack->loopState.history[0] = history.history[0];
                    unpack->loopState.history[1] = history.history[1];
                    decoded = unpack->decoder->Decode(&dest, count);
                    dest += decoded;
                    unpack->frame += decoded;
                    total += decoded;
                    count -= decoded;
                    unpack->savedLoopState = 1;
                } else {
                    history.history[0] = unpack->loopState.history[0];
                    history.history[1] = unpack->loopState.history[1];
                    unpack->decoder->SetState(&history);
                    float discarded[30];  // laid out like the decoder's cache: two history samples, then a block
                    float *discard = &discarded[2];
                    decoded = unpack->decoder->Decode(&discard, leadFrames);
                    unpack->frame += decoded;
                }
            } else {
                count -= decoded;
            }
        }
    } else {
        while (count > 0) {
            decoded = unpack->decoder->Decode(&dest, count);
            dest += decoded;
            count -= decoded;
            unpack->frame += decoded;
            total += decoded;
            if (decoded < count) {
                unpack->frame = unpack->loopStart;
                int frames = unpack->loopEnd - unpack->loopStart + 1;
                unpack->decoder->Feed(unpack->loopSamples, frames * 4, frames);
            }
        }
    }
    return total;
}

// Reports the current frame within the looping EA XA source.
unsigned int SFILTER_unpackgetframexalf(void *state) {
    return ((XAUNPACKLFSTATE *)state)->frame;
}

// Releases the decoder allocated for a looping EA XA source.
void SFILTER_unpackxalfrestore(void *state) {
    XAUNPACKLFSTATE *unpack = (XAUNPACKLFSTATE *)state;
    if (unpack->decoder != 0) {
        Snd::CEAXABLKDecf::operator delete(unpack->decoder);
    }
}

// Prepares either block-aligned XA looping or playback with a separate loop buffer.
void SFILTER_unpackxalfinit(void *state, UNPACKINITPARAMS *params) {
    XAUNPACKLFSTATE *unpack = (XAUNPACKLFSTATE *)state;
    unpack->link.filter = SFILTER_unpackxalf;
    unpack->link.restore = SFILTER_unpackxalfrestore;
    unpack->loopSamples = (unsigned char *)params->loopSamples;
    unpack->frame = 0;
    unpack->format = params->format;
    unpack->loopStart = params->loopStart;
    unpack->loopEnd = params->loopEnd;
    unpack->decoder = new Snd::CEAXABLKDecf;
    params->getFrame = SFILTER_unpackgetframexalf;
    if (unpack->format <= 2) {
        unpack->samples = (unsigned char *)params->samples;
        unpack->frames = params->frames;
        unpack->savedLoopState = 0;
        unpack->started = 0;
        unpack->sampleLoopStart = params->loopStart;
        unpack->sampleLoopEnd = params->loopEnd;
    } else {
        unpack->decoder->Feed(params->samples, unpack->loopStart * 4, unpack->loopStart);
    }
}
