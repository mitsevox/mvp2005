#ifndef VP6_QUANTIZE_H
#define VP6_QUANTIZE_H

// Scale indexed by the six-bit quantizer value from the frame header.
typedef struct {
    unsigned int values[64];
} VP6_QUANT_SCALE;

// In progress. The VP6 quantizer allocates this size and accesses the buffer pairs below.
typedef struct {
    unsigned int frameQIndex;
    unsigned int frameQScale;
    unsigned char unknown_008[0x30]; // Layout before the cached quantizer scale is unknown.
    unsigned int lastQScale;
    VP6_QUANT_SCALE acScale;
    const unsigned int *scanOrder;
    unsigned char quantIndex[64];
    short *dequant[2]; // Luma, then chroma.
    void *dequantAllocation[2];
    unsigned char unknown_190[0x800]; // Only whole-object allocation and clearing are established here.
} QUANTIZER;

void VP6_BuildQuantIndex_Generic(QUANTIZER *quantizer);
void VP6_InitQTables(QUANTIZER *quantizer, unsigned char version);
void VP6_UpdateQ(QUANTIZER *quantizer, int version);
QUANTIZER *VP6_CreateQuantizer(void);
void VP6_DeleteQuantizer(QUANTIZER **quantizer);
extern void (*VP6_BuildQuantIndex)(QUANTIZER *);
extern const unsigned char kBlockQuantTable[6];

// The step size of the first (DC) luma coefficient, by quality index.
extern const unsigned short VP6_DcQuant[64];

#endif
