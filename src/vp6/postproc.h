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
    unsigned char unknown_18[0x10]; // Configuration between block dimensions and scaling mode.
    unsigned int scaleMode;
    int interlaced;
    unsigned int scaledWidth;
    unsigned int scaledHeight;
} VP6_POSTPROC_CONFIG;

// In progress. Retail setup and processing establish the modes and buffer pairs.
typedef struct VP6_POSTPROC_INSTANCE {
    int version;
    unsigned char unknown_04[4]; // Layout before the postprocessing level is unknown.
    int level;
    int frameQIndex;
    unsigned char unknown_10[8]; // Layout before the fragment descriptors is unknown.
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
extern int *(*lbl_806EF3F4)(POSTPROC_INSTANCE *postProc, int limit);

void InitPostProcessing(const int *lumaScale, const int *chromaScale, const int *legacyScale,
                        unsigned int version);
POSTPROC_INSTANCE *CreatePostProcInstance(const VP6_POSTPROC_CONFIG *config);
void ChangePostProcConfiguration(POSTPROC_INSTANCE *postProc, const VP6_POSTPROC_CONFIG *config);
void DeletePostProcInstance(POSTPROC_INSTANCE **postProc);
void SetAddNoiseMode(POSTPROC_INSTANCE *postProc, int enabled);
void UpdateUMVBorder(const POSTPROC_INSTANCE *postProc, unsigned char *frame);

#endif
