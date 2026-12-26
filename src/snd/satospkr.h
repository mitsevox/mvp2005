#ifndef SND_SATOSPKR_H
#define SND_SATOSPKR_H

#include "snd/cmn/sndenum.h"

// The SN map signature names the pair and the target writes two adjacent speaker gains.
struct SNDGAINPAIR {
    float first;
    float second;
};

float SNDI_sin(float angle);
float SNDI_cos(float angle);

void SNDI_aztospkrvol(int azimuth, float *levels);
void SNDI_spkrconfig();
void SNDI_precalcaztospkrvol();
void SNDI_freespkrtable();

extern unsigned char *sndaztospkr_buf;
extern unsigned char *sndaztospkr[6];

// The angle of each speaker, and how many speakers there are with the bass one.
extern float lbl_8069CBA8[5];
extern unsigned char lbl_8069CBBC;
extern const unsigned char lbl_80609910[Snd::FOLDDOWNTARGET_MAX][6][6];
extern const unsigned char lbl_806099A0[6][6];

#endif
