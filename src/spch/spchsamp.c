/* FIFA and UEFA place the packed speech sample table readers in spchsamp.o. */
#include "spchsamp.h"

/* Looks up the parameter bytes for a sample. Code tables can omit that sample. */
unsigned char *iSPCH_GetSampleParmAddr(VOXBANKHDR *header, int sample) {
    unsigned char *parameters = 0;
    if (sample < header->sampleCount) {
        int stride = (header->parameterWidth & 0x7F) + 2;
        parameters = header->records + sample * stride + 2;
    }
    return parameters;
}

/* Returns the sample's byte range, using the table end for the last sample. */
int iSPCH_GetSampleSizeData(VOXBANKHDR *header, int sample, unsigned int *offset, unsigned int *size) {
    int found = 0;
    if (sample < header->sampleCount) {
        int stride = (header->parameterWidth & 0x7F) + 2;
        int last = sample + 1 >= header->sampleCount;
        unsigned char *record = header->records;
        unsigned int scale = (header->offsetScale + 1U) << 8;
        unsigned int start, end;

        record += sample * stride;
        start = ((record[0] << 8) + record[1]) * scale;
        if (last) {
            end = header->endOffset;
        } else {
            unsigned char *next = record + stride;
            end = (next[0] << 8) + next[1];
        }
        *offset = start;
        *size = end * scale - start;
        found = 1;
    }
    return found;
}
