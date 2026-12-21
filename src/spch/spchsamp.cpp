// Readers for the table of samples in a speech bank's header.
#include "spch.h"

// Returns the parameter bytes of a sample, or 0 when the bank has no such sample.
unsigned char* iSPCH_GetSampleParmAddr(VOXBANKHDR* header, int sample) {
    unsigned char* parameters = 0;
    if (sample < header->sampleCount) {
        int stride = (header->parameterWidth & 0x7F) + 2;
        parameters = header->records;
        parameters += sample * stride;
        parameters += 2;
    }
    return parameters;
}

// Finds where a sample starts in the bank and how long it is. The last sample ends with the bank.
int iSPCH_GetSampleSizeData(VOXBANKHDR* header, int sample, unsigned int* offset, unsigned int* size) {
    int found = 0;
    if (sample < header->sampleCount) {
        int stride = (header->parameterWidth & 0x7F) + 2;
        int scale = (header->offsetScale + 1) * 256;
        unsigned char* record = header->records;
        unsigned char* next;
        unsigned int start;
        unsigned int end;
        record += sample * stride;
        start = (record[0] << 8) + record[1];
        start *= scale;
        next = record + stride;
        if (sample + 1 >= header->sampleCount) {
            end = header->endOffset * scale;
        } else {
            end = (next[0] << 8) + next[1];
            end *= scale;
        }
        *offset = start;
        *size = end - start;
        found = 1;
    }
    return found;
}
