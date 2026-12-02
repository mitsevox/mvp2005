#ifndef SPCHSAMP_H
#define SPCHSAMP_H

/* In progress. The speech bank readers expose this prefix of the sample table. */
typedef struct VOXBANKHDR {
    unsigned char unk00[4]; /* Bytes before the sample parameters are unresolved. */
    unsigned char parameterWidth;
    unsigned char sampleCount;
    unsigned char unk06; /* This byte's role is unresolved. */
    unsigned char offsetScale;
    unsigned short endOffset;
    unsigned char unk0A[2]; /* Bytes between the end offset and the records are unresolved. */
    unsigned char records[1]; /* Variable-length records follow the header. */
} VOXBANKHDR;

unsigned char *iSPCH_GetSampleParmAddr(VOXBANKHDR *header, int sample);
int iSPCH_GetSampleSizeData(VOXBANKHDR *header, int sample, unsigned int *offset, unsigned int *size);

#endif
