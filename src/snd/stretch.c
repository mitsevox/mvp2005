// Both SN maps place these two time-stretch functions in stretch.o. Both edges remain provisional.
#include "snd/cmn/sndcmn.h"
#include "snd/stretch.h"

// Predicts how many new source frames the requested output needs without advancing the stream.
int stretchframesneeded(void *filter, int count) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    if (count <= state->outputFrames) {
        return 0;
    }
    unsigned char *actions = state->actions;
    int needed = 0;
    float error = state->timingError;
    int action = 0;
    count -= state->outputFrames;
    int frames = state->inputFrames;
    while (count > 0 && frames >= state->blockFrames) {
        int block = state->blockFrames;
        if (frames < block + block) {
            action = 0;
        } else {
            action = determineaction(block, state->ratio, &actions, &error);
        }
        int produced;
        int consumed;
        if (action >= 0) {
            consumed = state->blockFrames;
            produced = consumed + action;
        } else {
            consumed = state->blockFrames + state->blockFrames;
            produced = consumed + action;
        }
        frames -= consumed;
        needed += consumed;
        if (count <= produced) {
            count = 0;
        } else {
            count -= produced;
        }
    }
    if (action <= 0) {
        needed += state->blockFrames;
    }
    if (count > 0) {
        needed += count > frames ? frames : count;
    }
    if (needed > state->heldFrames) {
        return needed - state->heldFrames;
    }
    return 0;
}

// Produces stretched audio from the buffered overlap and the newly available source frames.
int stretch(void *filter, int count, float *input, float *output) {
    TIMESTRETCHSTATE *state = (TIMESTRETCHSTATE *)filter;
    int produced = transferframes(state, &count, &output);
    if (count == 0) {
        return produced;
    }
    int action = 0;
    while (count > 0 && state->inputFrames >= state->blockFrames) {
        if (state->inputFrames < state->blockFrames + state->blockFrames) {
            action = 0;
        } else {
            action = determineaction(state->blockFrames, state->ratio, &state->actions, &state->timingError);
        }
        applyaction(state, &input, action);
        produced += transferframes(state, &count, &output);
    }
    if (action > 0) {
        Snd::Util::MemCpy(state->overlap, input, state->blockFrames * sizeof(float));
        state->heldFrames = state->blockFrames;
        input += state->blockFrames;
    }
    if (count > 0) {
        int frames = count;
        if (frames > state->inputFrames) {
            frames = state->inputFrames;
        }
        produced += frames;
        Snd::Util::MemCpy(output, input, frames * sizeof(float));
        state->inputFrames -= frames;
    }
    return produced;
}
