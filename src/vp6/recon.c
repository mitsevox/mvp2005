// Measure local contrast using every other pixel and row of the prediction block.
unsigned int Var16Point(const unsigned char *pixels, int pitch)
{
    unsigned int sum = 0;
    unsigned int sumOfSquares = 0;
    int row;
    for (row = 0; row < 4; ++row) {
        unsigned int a = pixels[0];
        unsigned int b = pixels[2];
        unsigned int c = pixels[4];
        unsigned int d = pixels[6];
        sum += a;
        sum += b;
        sum += c;
        sum += d;
        sumOfSquares += a * a;
        sumOfSquares += b * b;
        sumOfSquares += c * c;
        sumOfSquares += d * d;
        pixels += pitch * 2;
    }
    return (16 * sumOfSquares - sum * sum) >> 8;
}
#include "pb_globals.h"

extern void (*lbl_806EF43C)(const unsigned char *, unsigned char *, int, int);
extern void (*lbl_806EF3A4)(int, unsigned char *, int);
extern void (*lbl_806EF3A0)(int, unsigned char *, int);


// Copy the motion-compensated reference neighborhood and filter its crossed block edges.
void VP6_PredictFiltered(PB_INSTANCE *pbi, const unsigned char *reference, int motionX, int motionY)
{
    unsigned char *prediction = pbi->predictionArea;
    int x, y;
    int edgeX, edgeY;

    if (motionX > 0) {
        x = motionX >> pbi->motionShift;
    } else {
        x = -(-motionX >> pbi->motionShift);
    }
    if (motionY > 0) {
        y = motionY >> pbi->motionShift;
    } else {
        y = -(-motionY >> pbi->motionShift);
    }
    lbl_806EF43C(reference + (pbi->referencePitch * y + x - pbi->blockPitch * 2 - 2),
        prediction, pbi->blockPitch, 16);

    edgeX = (8 - (x & 7)) & 7;
    edgeY = (8 - (y & 7)) & 7;
    if (edgeX != 0) {
        lbl_806EF3A4(pbi->quantizer->frameQIndex, prediction + (edgeX + 2), 16);
    }
    if (edgeY != 0) {
        lbl_806EF3A0(pbi->quantizer->frameQIndex, prediction + (edgeY * 16 + 32), 16);
    }
}
