#ifndef VP6_DECODER_H
#define VP6_DECODER_H

struct PB_INSTANCE;
struct VP6_POSTPROC_INSTANCE;

// Retail frame copies provide the signed dimensions and separate plane strides.
typedef struct VP6_YUV_BUFFER {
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

// Selector values for the playback controls and external reference picture.
enum {
    PBC_SET_POSTPROCESSING_LEVEL = 0,
    PBC_SET_CPU_FREE = 1,
    PBC_SET_BLACK_CLAMP = 5,
    PBC_SET_WHITE_CLAMP = 6,
    PBC_SET_REFERENCE_FRAME = 7,
    PBC_SET_DEINTERLACE = 8,
    PBC_SET_ADD_NOISE = 9
};

#ifdef __cplusplus
extern "C" {
#endif

void VP6_VPInitLibrary(void);
void VP6_VPDeInitLibrary(void);
int VP6_StartDecoder(struct PB_INSTANCE **pbi, unsigned int width, unsigned int height);
void VP6_SetPbParam(struct PB_INSTANCE *pbi, unsigned int command, unsigned long parameter);
int VP6_StopDecoder(struct PB_INSTANCE **pbi);
void CopyFrame(const struct VP6_POSTPROC_INSTANCE *postProc, const VP6_YUV_BUFFER *picture,
               unsigned char *frame);

#ifdef __cplusplus
}
#endif

#endif
