#ifndef VP6_VPUTIL_H
#define VP6_VPUTIL_H

// Convert inverse-quantized coefficients into an eight-by-eight residual block.
typedef void (*VP6_IDCT)(const short *coefficients, const short *quant, short *residual);

void fillidctconstants(void);
void UtilMachineSpecificConfig(void);
void ClearSysState_C(void);
void ScalarReconInterHalfPixel2(short *block, unsigned char *dest, const unsigned char *first,
                               const unsigned char *second, const short *residual, int pitch);
void AverageBlock_C(const unsigned char *first, const unsigned char *second, short *average, int pitch);
void SubtractBlock_C(const unsigned char *source, short *difference, int pitch);
void CopyBlock_C(const unsigned char *source, unsigned char *dest, int pitch);
void Copy12x12_C(const unsigned char *source, unsigned char *dest, int srcPitch, int dstPitch);
void FilterBlockBil_8_C(const unsigned char *first, const unsigned char *second, unsigned char *dest,
                       int pitch, unsigned int x, unsigned int y);
void FilterBlock1d(const unsigned char *source, short *dest, int pitch, int step,
                   unsigned int height, unsigned int width, const int *filter);
void FilterBlock2d(const unsigned char *source, short *dest, int pitch,
                   const int *horizontal, const int *vertical);

extern int VP6_ModeUsesMC[10];

extern void (*lbl_806EF424)(void);
extern void (*lbl_806EF414)(short *, unsigned char *, const short *, int);
extern void (*lbl_806EF418)(short *, unsigned char *, const unsigned char *, const short *, int);
extern void (*lbl_806EF41C)(short *, unsigned char *, const unsigned char *, const unsigned char *, const short *, int);
extern void (*lbl_806EF434)(const unsigned char *, const unsigned char *, short *, int);
extern void (*lbl_806EF430)(const unsigned char *, short *, int);
extern void (*lbl_806EF428)(const short *, const short *, unsigned char *, int);
extern void (*lbl_806EF42C)(const unsigned char *, short *, int);
extern void (*lbl_806EF438)(const unsigned char *, unsigned char *, int);
extern void (*lbl_806EF43C)(const unsigned char *, unsigned char *, int, int);
extern void (*lbl_806EF440)(const unsigned char *, const unsigned char *, unsigned char *, int, unsigned int, unsigned int);
extern void (*lbl_806EF444)(const unsigned char *, const unsigned char *, short *, int, unsigned int, unsigned int, int);

#endif
