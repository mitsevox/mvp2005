#ifndef VP6_QUANTIZE_H
#define VP6_QUANTIZE_H

// In progress. The VP6 quantizer allocates this size and accesses the buffer pairs below.
typedef struct {
    unsigned char unknown_000[0x13c]; // Fields before the scan tables are outside this reconstruction.
    const unsigned int *scanOrder;
    unsigned char quantIndex[64];
    short *dequantY;
    short *dequantUV;
    void *dequantYAllocation;
    void *dequantUVAllocation;
    unsigned char unknown_190[0x800]; // Only whole-object allocation and clearing are established here.
} QUANTIZER;

void VP6_BuildQuantIndex_Generic(QUANTIZER *quantizer);
void VP6_DeleteQuantizer(QUANTIZER **quantizer);
extern void (*VP6_BuildQuantIndex)(QUANTIZER *);

#endif
