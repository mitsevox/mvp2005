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

extern unsigned char *lbl_806AA4E4;
extern unsigned char *lbl_806AA4E8[6];

// The angle of each speaker, and how many speakers there are with the bass one.
extern float lbl_8069CBA8[5];
extern unsigned char lbl_8069CBBC;
extern const signed char lbl_80609910[Snd::FOLDDOWNTARGET_MAX + 1][6][6];

#endif
