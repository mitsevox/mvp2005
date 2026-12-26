#ifndef SND_STRETCH_H
#define SND_STRETCH_H

#include "snd/cmn/sndfilter.h"

// In progress. The maps name the state and the retail filter fixes its buffer and counter offsets.
struct TIMESTRETCHSTATE {
    SNDFILTERLINK link;
    unsigned char *actions;
    int packetHandle;
    float ratio;
    float timingError;
    int blockFrames;
    int inputFrames;
    int heldFrames;
    int outputFrames;
    int outputIndex;
    float overlap[510];
    float output[1020];
    void *scratch;
    int scratchFrames;
    int scratchThreshold;
};

int determineaction(int count, float ratio, unsigned char **actions, float *timingError);
void applyaction(TIMESTRETCHSTATE *state, float **input, int action);
void crossfade(float *from, float *to, float *output, int count, int offset);
int transferframes(TIMESTRETCHSTATE *state, int *count, float **output);
int stretchframesneeded(void *filter, int count);
int stretch(void *filter, int count, float *input, float *output);
int SFILTER_timestretchinit(TIMESTRETCHSTATE *state, unsigned char *data, int voice);
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *state, int ratio);

#endif
