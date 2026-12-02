#ifndef SND_SATOSPKR_H
#define SND_SATOSPKR_H

// The SN map signature names the pair and the target writes two adjacent speaker gains.
struct SNDGAINPAIR {
    float first;
    float second;
};

float SNDI_sin(float angle);
float SNDI_cos(float angle);

extern unsigned char *lbl_806AA4E4;
extern unsigned char *lbl_806AA4E8[6];
extern int lbl_8069CBC0;

#endif
