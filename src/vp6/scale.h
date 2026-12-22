#ifndef VP6_SCALE_H
#define VP6_SCALE_H

// Stretch one row of a band, then blend the rows of a stretched band in place.
typedef void (*LINE_SCALE)(const unsigned char *source, unsigned int width, unsigned char *dest,
                           unsigned int destWidth);
typedef void (*BAND_SCALE)(unsigned char *band, unsigned int pitch, unsigned int width);

extern BAND_SCALE lbl_806EF3B0;
extern BAND_SCALE lbl_806EF3B4;
extern BAND_SCALE lbl_806EF3B8;
extern BAND_SCALE lbl_806EF3BC;
extern LINE_SCALE lbl_806EF3C0;
extern LINE_SCALE lbl_806EF3C4;
extern LINE_SCALE lbl_806EF3C8;
extern BAND_SCALE lbl_806EF3CC;
extern BAND_SCALE lbl_806EF3D0;

void HorizontalLine_4_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void HorizontalLine_3_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void HorizontalLine_1_2_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);

#endif
