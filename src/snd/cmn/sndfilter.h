#ifndef SNDFILTER_H
#define SNDFILTER_H

// The SN maps supply the converter state name. Its initializer writes the two fields shown here.
struct FT24_32STATE {
    int (*filter)(void *, int, void *, void *, int);
    int unk04;
};

int SFILTER_ft24_32(void *state, int count, void *input, void *output, int channels);
void SFILTER_ft24_32init(FT24_32STATE *state);

#endif
