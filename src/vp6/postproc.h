#ifndef VP6_POSTPROC_H
#define VP6_POSTPROC_H

// In progress. Retail setup and processing establish these mode offsets.
typedef struct {
    unsigned char unknown_00[0xc]; // Layout before the frame quantizer index is unknown.
    int frameQIndex;
    unsigned char unknown_10[8]; // Layout before the fragment descriptors is unknown.
    const unsigned char *fragmentInfo;
    unsigned int fragmentInfoStride;
    unsigned int codedMask;
    int *fragmentQIndex;
    unsigned char unknown_28[0x44]; // Layout before the stream's scan mode is unknown.
    int interlaced;
    unsigned char unknown_70[0x1c]; // Layout before the fragment count is unknown.
    unsigned int fragmentCount;
    unsigned char unknown_90[0x30]; // Layout before the filter controls is unknown.
    int deInterlace;
    int addNoise;
} POSTPROC_INSTANCE;

#endif
