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

// Stretch one row of a band, then blend the rows of a stretched band in place.
typedef void (*LINE_SCALE)(const unsigned char *source, unsigned int width, unsigned char *dest,
                           unsigned int destWidth);
typedef void (*BAND_SCALE)(unsigned char *band, unsigned int pitch, unsigned int width);

// Clean the ringing around the edges in one 8x8 block, copying it from the source picture.
typedef void (*DERING_BLOCK)(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                             unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);

// Filter one band beginning at the indicated fragment in the current picture.
typedef void (*DEBLOCK_BAND)(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                             unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                             unsigned int firstFragment, const int *scale);

extern const int *DCQuantScaleV2;
extern const int *DCQuantScaleUV;
extern const int *DCQuantScaleV1;
extern const int *DeblockLimitValuesV2;
extern int DeringModifierV1[64];

// The routines of the postprocessor. PostProcMachineSpecificConfig picks them for the processor.
extern void (*FilteringVert_12)(int qIndex, unsigned char *pixels, int pitch);
extern void (*FilteringHoriz_12)(int qIndex, unsigned char *pixels, int pitch);
extern void (*FilteringVert_8)(int qIndex, unsigned char *pixels, int pitch);
extern void (*FilteringHoriz_8)(int qIndex, unsigned char *pixels, int pitch);
extern BAND_SCALE VerticalBand_4_5_Scale;
extern BAND_SCALE LastVerticalBand_4_5_Scale;
extern BAND_SCALE VerticalBand_3_5_Scale;
extern BAND_SCALE LastVerticalBand_3_5_Scale;
extern LINE_SCALE HorizontalLine_1_2_Scale;
extern LINE_SCALE HorizontalLine_3_5_Scale;
extern LINE_SCALE HorizontalLine_4_5_Scale;
extern BAND_SCALE VerticalBand_1_2_Scale;
extern BAND_SCALE LastVerticalBand_1_2_Scale;
extern void (*FilterHoriz_Simple)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                                  const int *bounds);
extern void (*FilterVert_Simple)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                                 const int *bounds);
extern DERING_BLOCK DeringBlockWeak;
extern DERING_BLOCK DeringBlockStrong;
extern DEBLOCK_BAND DeblockLoopFilteredBand;
extern DEBLOCK_BAND DeblockNonFilteredBand;
extern DEBLOCK_BAND DeblockNonFilteredBandNewFilter;
extern int *(*SetupBoundingValueArray)(POSTPROC_INSTANCE *postProc, int limit);
extern int *(*SetupDeblockValueArray)(POSTPROC_INSTANCE *postProc, int limit);
extern void (*FilterHoriz)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                           const int *bounds);
extern void (*FilterVert)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                          const int *bounds);
extern void (*ClampLevels)(const POSTPROC_INSTANCE *postProc, int black, int white,
                           unsigned char *dest, const unsigned char *source);
extern void (*FastDeInterlace)(const unsigned char *source, unsigned char *dest, int width,
                               int height, int pitch);
extern void (*PlaneAddNoise)(unsigned char *start, unsigned int width, unsigned int height,
                             int pitch, int qIndex);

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
