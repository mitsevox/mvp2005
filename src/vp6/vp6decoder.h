#ifndef VP6_DECODER_H
#define VP6_DECODER_H

struct PB_INSTANCE;

// Retail frame copies provide the signed dimensions and separate plane strides.
typedef struct {
    int yWidth;
    int yHeight;
    int yStride;
    int uvWidth;
    int uvHeight;
    int uvStride;
    unsigned char *yBuffer;
    unsigned char *uBuffer;
    unsigned char *vBuffer;
} VP6_YUV_BUFFER;

#ifdef __cplusplus
extern "C" {
#endif

void VP6_VPInitLibrary(void);
void VP6_VPDeInitLibrary(void);
int VP6_StopDecoder(struct PB_INSTANCE **pbi);

#ifdef __cplusplus
}
#endif

#endif
