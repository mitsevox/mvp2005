#ifndef VP6_POSTPROC_H
#define VP6_POSTPROC_H

// In progress. Retail setup and processing establish the modes and buffer pairs.
typedef struct {
    unsigned char unknown_00[0xc]; // Layout before the frame quantizer index is unknown.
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
    unsigned char unknown_38[4]; // Field between the filtering tables.
    int *deblockValues;
    unsigned char unknown_40[4]; // Frame configuration field before the luma height.
    unsigned int height;
    unsigned char unknown_48[0x24]; // Frame configuration fields before the scan mode.
    int interlaced;
    unsigned char unknown_70[0x1c]; // Layout before the fragment count is unknown.
    unsigned int fragmentCount;
    unsigned char unknown_90[8]; // Fields between the fragment count and the luma stride.
    unsigned int yPitch;
    unsigned char unknown_9c[4]; // Field before the original buffer allocations.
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

typedef struct VP6_POSTPROC_CONFIG VP6_POSTPROC_CONFIG;

POSTPROC_INSTANCE *CreatePostProcInstance(const VP6_POSTPROC_CONFIG *config);
void DeletePostProcInstance(POSTPROC_INSTANCE **postProc);

#endif
