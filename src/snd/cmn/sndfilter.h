#ifndef SNDFILTER_H
#define SNDFILTER_H

typedef int (*SNDFILTERFN)(void *, int, void *, void *, int);

// The shared chain prefix follows the link and callback accesses in sfilter.o.
struct SNDFILTERLINK {
    SNDFILTERFN filter;
    void (*restore)(void *);
    SNDFILTERLINK *next;
    int unk0C;        // The creator clears this word. Its use is unresolved.
    SNDFILTERLINK *prev;
    int unk14;        // The creator clears this word. Its use is unresolved.
    unsigned short priority;
    unsigned char channel; // Which channel of its sample the filter works on.
    unsigned char unk1B; // The creator clears this byte. Its use is unresolved.
};

// The SN maps supply the name of the converter's state. It holds only the chain link.
struct FT24_32STATE {
    SNDFILTERLINK link;
};

int SFILTER_ft24_32(void *state, int count, void *input, void *output, int channels);
void SFILTER_ft24_32init(FT24_32STATE *state);

extern "C" void SFILTER_add(SNDFILTERLINK **head, SNDFILTERLINK *filter);
extern "C" void SFILTER_remove(SNDFILTERLINK **head, SNDFILTERLINK *filter);

// SN names the FIR state. sfir8.o reads eight history samples and five weights for the symmetric taps.
struct SNDFIRSTATE {
    float history[8];
    float coeffs[5];
    float cutoff;     // Where the high pass starts, 1.0 being half the sample rate.
    float highCutoff; // Where the low pass ends.
};

// What calcFIRCoeffs makes the filter let through.
enum {
    FIR_LOWPASS = 2,
    FIR_HIGHPASS = 3,
    FIR_BANDPASS = 4
};

// SN names the high-pass state. The filter keeps one FIR state after the chain link.
struct HPFSTATE {
    SNDFILTERLINK link;
    SNDFIRSTATE fir;
};

// The sflpf.o loop reads its accumulator and two gains from a common base.
struct LPFRCDATA {
    float last;
    float feedback;
    float gain;
};

// SN names the RC state. sflpf.o places the recurrence after the chain link.
struct LPFRCSTATE {
    SNDFILTERLINK link;
    LPFRCDATA data;
};

typedef void (*RSFPROC)(int, float *, float *, int *, unsigned int *, unsigned int, unsigned int);

// SN names the resampler state. sfrsf.o exposes the fixed-point phase and four carried samples.
struct RSFSTATE {
    SNDFILTERLINK link;
    int pitch;
    unsigned int phase;
    RSFPROC resample;
    short primed;
    short historyCount;
    float history[4];
};

void SNDI_fir8init(SNDFIRSTATE *state);
void SNDI_fir8(SNDFIRSTATE *state, int count, void *input, void *output);
void calcFIRCoeffs(SNDFIRSTATE *state, int mode);
extern "C" void rsflc(int count, float *input, float *output, int *position,
                      unsigned int *phase, unsigned int stepHigh, unsigned int stepLow);
int SFILTER_hpfFIR8(void *state, int count, void *input, void *output, int channels);
int SFILTER_createHPFFIR8(HPFSTATE *state);
void SFILTER_modifyHPFFIR8(HPFSTATE *state, int *params);
int SFILTER_lpfRC(void *state, int count, void *input, void *output, int channels);
int SFILTER_createLPFRC(LPFRCSTATE *state);
void SFILTER_modifyLPFRC(LPFRCSTATE *state, int *params);
int SFILTER_rsf(void *state, int count, void *input, void *output, int channels);
void SFILTER_rsfsetpitch(RSFSTATE *state, int pitch);
void SFILTER_rsfinit(RSFSTATE *state, int, int quality);

#endif
