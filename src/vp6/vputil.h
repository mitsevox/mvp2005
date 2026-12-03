#ifndef VP6_VPUTIL_H
#define VP6_VPUTIL_H

void fillidctconstants(void);
void UtilMachineSpecificConfig(void);
void FilterBlock1d(const unsigned char *source, short *dest, int pitch, int step,
                   unsigned int height, unsigned int width, const int *filter);
void FilterBlock2d(const unsigned char *source, short *dest, int pitch,
                   const int *horizontal, const int *vertical);

#endif
