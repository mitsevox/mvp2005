// Aligned SND maps identify the time-stretch filter callbacks within this provisional split.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/cmn/sndtag.h"
#include "snd/stretch.h"
#include "libc/string.h"

// Converts the mixer's fixed-point ratio with twelve fractional bits to float.
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *state, int ratio) {
    state->ratio = ratio * (1.0f / 4096.0f);
}

// Releases alternate input storage when the voice drops its stretch filter.
void SFILTER_timestretchrestore(void *filter) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    if (state->scratch) {
        SNDMEMI_free(state->scratch);
        state->scratch = 0;
        state->scratchFrames = 0;
    }
}

// Runs the upstream filter and delivers the requested stretched output.
int SFILTER_timestretch(void *filter, int count, void *input, void *output, int) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    if (!state->inputFrames) {
        return state->link.next->filter(state->link.next, 200, output, input, state->link.channels);
    }
    int needed = stretchframesneeded(state, count);
    if (state->packetHandle >= 0 && needed > SNDPKTPLAY_framesoutstanding(state->packetHandle)) {
        return 0;
    }
    if (needed > 0) {
        if (needed * (int)sizeof(float) > state->scratchThreshold) {
            int scratchFrames = (needed & ~63) + 64;
            if (state->scratchFrames < scratchFrames) {
                Snd::Util::ReallocBuf(&state->scratch, &state->scratchFrames, scratchFrames, sizeof(float));
            }
            input = (float *)state->scratch + 2;
        }
        int produced = state->link.next->filter(state->link.next, needed, output, input, state->link.channels);
        if (produced <= 0) {
            return produced;
        }
    }
    int produced = stretch(state, count, (float *)input, (float *)output);
    if (produced < count) {
        memset((float *)output + produced, 0, (count - produced) * sizeof(float));
    }
    return count;
}

// Attaches the timing stream and prepares the filter for its first audio block.
int SFILTER_timestretchinit(TIMESTRETCHSTATE *state, unsigned char *data, int voice) {
    state->link.filter = SFILTER_timestretch;
    state->link.restore = SFILTER_timestretchrestore;
    if (voice >= 0) {
        state->packetHandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(voice));
    } else {
        state->packetHandle = -1;
    }
    state->actions = data + 6;
    state->ratio = 1.0f;
    state->timingError = 0.0f;
    state->blockFrames = data[1] * 2;
    state->inputFrames = SNDI_getb(data + 2, 4);
    state->heldFrames = 0;
    state->outputFrames = 0;
    state->outputIndex = 0;
    state->scratch = 0;
    state->scratchFrames = 0;
    state->scratchThreshold = 0xABC;
    return 0;
}
