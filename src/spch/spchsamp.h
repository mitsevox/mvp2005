#ifndef SPCHSAMP_H
#define SPCHSAMP_H

/* In progress. The speech bank readers expose this prefix of the sample table. */
typedef struct VOXBANKHDR {
    unsigned short bank;
    unsigned short subBank;
    unsigned char parameterWidth;
    unsigned char sampleCount;
    unsigned char unk06; /* This byte's role is unresolved. */
    unsigned char offsetScale;
    unsigned short endOffset;
    unsigned short sampleBound;
    unsigned char records[1]; /* Variable-length records follow the header. */
} VOXBANKHDR;

/* Entries associate a loaded bank's packed header with its handle. */
typedef struct SPCHBankEntry {
    int handle;
    VOXBANKHDR *header;
} SPCHBankEntry;

extern SPCHBankEntry *lbl_806243F8;
extern unsigned int lbl_806243FC;
extern int lbl_80624400;
extern int lbl_80624404;

unsigned char *iSPCH_GetSampleParmAddr(VOXBANKHDR *header, int sample);
int iSPCH_GetSampleSizeData(VOXBANKHDR *header, int sample, unsigned int *offset, unsigned int *size);

#endif
