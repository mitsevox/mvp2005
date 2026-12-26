#ifndef VP6_POSTPROC_H
#define VP6_POSTPROC_H

// In progress. The decoder and postprocessor both copy this 0x38-byte configuration.
typedef struct VP6_POSTPROC_CONFIG {
    unsigned int width;
    unsigned int height;
    unsigned int yPitch;
    unsigned int uvPitch;
    unsigned int blockWidth;
    unsigned int blockHeight;
    int horizontalScale;
    int horizontalRatio;
    int verticalScale;
    int verticalRatio;
    unsigned int scaleMode;
    int interlaced;
    unsigned int scaledWidth;
    unsigned int scaledHeight;
} VP6_POSTPROC_CONFIG;

// In progress. Retail setup and processing establish the modes and buffer pairs.
typedef struct VP6_POSTPROC_INSTANCE {
    int version;
    int frameType;
    int level;
    int frameQIndex;
    const unsigned char *decodedFrame;
    unsigned char *output;
    const unsigned char *fragmentInfo;
    unsigned int fragmentInfoStride;
    unsigned int codedMask;
    int *fragmentQIndex;
    int *variances;
    unsigned char *fragmentBytes;
    unsigned char unknown_30[4]; // Field before the loop filter's bounding table.
    int *boundingValues;
    int *deblockBounds;
    int *deblockValues;
    VP6_POSTPROC_CONFIG config;
    unsigned int yOffset;
    unsigned int uOffset;
    unsigned int vOffset;
    unsigned int yFragmentCount;
    unsigned int uvFragmentCount;
    unsigned int fragmentCount;
    unsigned int horizontalFragments;
    unsigned int verticalFragments;
    unsigned int yPitch;
    unsigned int uvPitch;
    void *boundingValuesAllocation;
    void *deblockValuesAllocation;
    void *fragmentQIndexAllocation;
    void *variancesAllocation;
    void *fragmentBytesAllocation;
    unsigned int verticalBorder;
    void *frameAllocation;
    unsigned char *frame;
    int deInterlace;
    int addNoise;
} POSTPROC_INSTANCE;

extern const int *lbl_806EF454;
extern const int *lbl_806EF448;
extern const int *lbl_806EF44C;
extern const int *lbl_806EF450;
extern int DeringModifierV1[64];
extern int *(*lbl_806EF3F0)(POSTPROC_INSTANCE *postProc, int limit);
extern int *(*lbl_806EF3F4)(POSTPROC_INSTANCE *postProc, int limit);
extern void (*lbl_806EF400)(const POSTPROC_INSTANCE *postProc, int black, int white, unsigned char *dest,
                            const unsigned char *source);
extern void (*lbl_806EF404)(const unsigned char *source, unsigned char *dest, int width, int height,
                            int pitch);
extern void (*lbl_806EF408)(unsigned char *start, unsigned int width, unsigned int height, int pitch,
                            int qIndex);

void PostProcMachineSpecificConfig(unsigned int version);
void ClampLevels_C(const POSTPROC_INSTANCE *postProc, int black, int white, unsigned char *dest,
                   const unsigned char *source);
void CFastDeInterlace(const unsigned char *source, unsigned char *dest, int width, int height, int pitch);
void PlaneAddNoise_C(unsigned char *start, unsigned int width, unsigned int height, int pitch, int qIndex);

void InitPostProcessing(const int *lumaScale, const int *chromaScale, const int *legacyScale,
                        unsigned int version);
POSTPROC_INSTANCE *CreatePostProcInstance(const VP6_POSTPROC_CONFIG *config);
void ChangePostProcConfiguration(POSTPROC_INSTANCE *postProc, const VP6_POSTPROC_CONFIG *config);
int AllocatePostProcBuffers(POSTPROC_INSTANCE *postProc);
void DeletePostProcInstance(POSTPROC_INSTANCE **postProc);
void SetPPInterlacedMode(POSTPROC_INSTANCE *postProc, int interlaced);
void SetDeInterlaceMode(POSTPROC_INSTANCE *postProc, int enabled);
void SetAddNoiseMode(POSTPROC_INSTANCE *postProc, int enabled);
void PostProcess(POSTPROC_INSTANCE *postProc, int version, int frameType, int level, int frameQIndex,
                 const unsigned char *decodedFrame, unsigned char *output,
                 const unsigned char *fragmentInfo, unsigned int fragmentInfoStride,
                 unsigned int codedMask);
void DeringFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest);
void DeringFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest);
void UpdateUMVBorder(const POSTPROC_INSTANCE *postProc, unsigned char *frame);

#endif
