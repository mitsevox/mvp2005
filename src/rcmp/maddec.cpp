#include "maddec.h"
#include "madidct.h"
#include "realcore/realmath.h"

const unsigned char* maddataptr;
unsigned int madshiftreg;
int madbitcount;
int madvlctbl1[512];
int madvlctbl2[256];
int madvlctbl3[256];
int madquant[64];
static int initflag;
static int motionframe;

// Map signed reconstructed samples to the encoded byte range.
static unsigned char clipbiastbl[512];

// The DC lookup packs a signed delta in the high bits and its code length in the low byte.
static int deltatable[64];

static const MAD_CODE encodetbl1[95] = {
    {  2, 0xfe00, 0, 0x8000 },
    {  3, 0x0001, 0, 0xc000 },
    {  3, 0x03ff, 0, 0xe000 },
    {  4, 0x0401, 0, 0x6000 },
    {  4, 0x07ff, 0, 0x7000 },
    {  5, 0x0002, 0, 0x4000 },
    {  5, 0x03fe, 0, 0x4800 },
    {  5, 0x0801, 0, 0x5000 },
    {  5, 0x0bff, 0, 0x5800 },
    {  6, 0x0003, 0, 0x2800 },
    {  6, 0x03fd, 0, 0x2c00 },
    {  6, 0x0c01, 0, 0x3800 },
    {  6, 0x0fff, 0, 0x3c00 },
    {  6, 0x1001, 0, 0x3000 },
    {  6, 0x13ff, 0, 0x3400 },
    {  7, 0x0402, 0, 0x1800 },
    {  7, 0x07fe, 0, 0x1a00 },
    {  7, 0x1401, 0, 0x1c00 },
    {  7, 0x17ff, 0, 0x1e00 },
    {  7, 0x1801, 0, 0x1400 },
    {  7, 0x1bff, 0, 0x1600 },
    {  7, 0x1c01, 0, 0x1000 },
    {  7, 0x1fff, 0, 0x1200 },
    {  8, 0x0004, 0, 0x0c00 },
    {  8, 0x03fc, 0, 0x0d00 },
    {  8, 0x0802, 0, 0x0800 },
    {  8, 0x0bfe, 0, 0x0900 },
    {  8, 0x2001, 0, 0x0e00 },
    {  8, 0x23ff, 0, 0x0f00 },
    {  8, 0x2401, 0, 0x0a00 },
    {  8, 0x27ff, 0, 0x0b00 },
    {  9, 0x0005, 0, 0x2600 },
    {  9, 0x03fb, 0, 0x2680 },
    {  9, 0x0006, 0, 0x2100 },
    {  9, 0x03fa, 0, 0x2180 },
    {  9, 0x0403, 0, 0x2500 },
    {  9, 0x07fd, 0, 0x2580 },
    {  9, 0x0c02, 0, 0x2400 },
    {  9, 0x0ffe, 0, 0x2480 },
    {  9, 0x2801, 0, 0x2700 },
    {  9, 0x2bff, 0, 0x2780 },
    {  9, 0x2c01, 0, 0x2300 },
    {  9, 0x2fff, 0, 0x2380 },
    {  9, 0x3001, 0, 0x2200 },
    {  9, 0x33ff, 0, 0x2280 },
    {  9, 0x3401, 0, 0x2000 },
    {  9, 0x37ff, 0, 0x2080 },
    { 11, 0x0007, 0, 0x0280 },
    { 11, 0x03f9, 0, 0x02a0 },
    { 11, 0x0404, 0, 0x0300 },
    { 11, 0x07fc, 0, 0x0320 },
    { 11, 0x0803, 0, 0x02c0 },
    { 11, 0x0bfd, 0, 0x02e0 },
    { 11, 0x1002, 0, 0x03c0 },
    { 11, 0x13fe, 0, 0x03e0 },
    { 11, 0x1402, 0, 0x0240 },
    { 11, 0x17fe, 0, 0x0260 },
    { 11, 0x3801, 0, 0x0380 },
    { 11, 0x3bff, 0, 0x03a0 },
    { 11, 0x3c01, 0, 0x0340 },
    { 11, 0x3fff, 0, 0x0360 },
    { 11, 0x4001, 0, 0x0200 },
    { 11, 0x43ff, 0, 0x0220 },
    { 13, 0x0008, 0, 0x01d0 },
    { 13, 0x03f8, 0, 0x01d8 },
    { 13, 0x0009, 0, 0x0180 },
    { 13, 0x03f7, 0, 0x0188 },
    { 13, 0x000a, 0, 0x0130 },
    { 13, 0x03f6, 0, 0x0138 },
    { 13, 0x000b, 0, 0x0100 },
    { 13, 0x03f5, 0, 0x0108 },
    { 13, 0x0405, 0, 0x01b0 },
    { 13, 0x07fb, 0, 0x01b8 },
    { 13, 0x0804, 0, 0x0140 },
    { 13, 0x0bfc, 0, 0x0148 },
    { 13, 0x0c03, 0, 0x01c0 },
    { 13, 0x0ffd, 0, 0x01c8 },
    { 13, 0x1003, 0, 0x0120 },
    { 13, 0x13fd, 0, 0x0128 },
    { 13, 0x1802, 0, 0x01e0 },
    { 13, 0x1bfe, 0, 0x01e8 },
    { 13, 0x1c02, 0, 0x0150 },
    { 13, 0x1ffe, 0, 0x0158 },
    { 13, 0x2002, 0, 0x0110 },
    { 13, 0x23fe, 0, 0x0118 },
    { 13, 0x4401, 0, 0x01f0 },
    { 13, 0x47ff, 0, 0x01f8 },
    { 13, 0x4801, 0, 0x01a0 },
    { 13, 0x4bff, 0, 0x01a8 },
    { 13, 0x4c01, 0, 0x0190 },
    { 13, 0x4fff, 0, 0x0198 },
    { 13, 0x5001, 0, 0x0170 },
    { 13, 0x53ff, 0, 0x0178 },
    { 13, 0x5401, 0, 0x0160 },
    { 13, 0x57ff, 0, 0x0168 },
};

static const MAD_CODE encodetbl2[128] = {
    {  6, 0x000c, 0, 0xd000 },
    {  6, 0x03f4, 0, 0xd400 },
    {  6, 0x000d, 0, 0xc800 },
    {  6, 0x03f3, 0, 0xcc00 },
    {  6, 0x000e, 0, 0xc000 },
    {  6, 0x03f2, 0, 0xc400 },
    {  6, 0x000f, 0, 0xb800 },
    {  6, 0x03f1, 0, 0xbc00 },
    {  6, 0x0406, 0, 0xb000 },
    {  6, 0x07fa, 0, 0xb400 },
    {  6, 0x0407, 0, 0xa800 },
    {  6, 0x07f9, 0, 0xac00 },
    {  6, 0x0805, 0, 0xa000 },
    {  6, 0x0bfb, 0, 0xa400 },
    {  6, 0x0c04, 0, 0x9800 },
    {  6, 0x0ffc, 0, 0x9c00 },
    {  6, 0x1403, 0, 0x9000 },
    {  6, 0x17fd, 0, 0x9400 },
    {  6, 0x2402, 0, 0x8800 },
    {  6, 0x27fe, 0, 0x8c00 },
    {  6, 0x2802, 0, 0x8000 },
    {  6, 0x2bfe, 0, 0x8400 },
    {  6, 0x5801, 0, 0xf800 },
    {  6, 0x5bff, 0, 0xfc00 },
    {  6, 0x5c01, 0, 0xf000 },
    {  6, 0x5fff, 0, 0xf400 },
    {  6, 0x6001, 0, 0xe800 },
    {  6, 0x63ff, 0, 0xec00 },
    {  6, 0x6401, 0, 0xe000 },
    {  6, 0x67ff, 0, 0xe400 },
    {  6, 0x6801, 0, 0xd800 },
    {  6, 0x6bff, 0, 0xdc00 },
    {  7, 0x0010, 0, 0x7c00 },
    {  7, 0x03f0, 0, 0x7e00 },
    {  7, 0x0011, 0, 0x7800 },
    {  7, 0x03ef, 0, 0x7a00 },
    {  7, 0x0012, 0, 0x7400 },
    {  7, 0x03ee, 0, 0x7600 },
    {  7, 0x0013, 0, 0x7000 },
    {  7, 0x03ed, 0, 0x7200 },
    {  7, 0x0014, 0, 0x6c00 },
    {  7, 0x03ec, 0, 0x6e00 },
    {  7, 0x0015, 0, 0x6800 },
    {  7, 0x03eb, 0, 0x6a00 },
    {  7, 0x0016, 0, 0x6400 },
    {  7, 0x03ea, 0, 0x6600 },
    {  7, 0x0017, 0, 0x6000 },
    {  7, 0x03e9, 0, 0x6200 },
    {  7, 0x0018, 0, 0x5c00 },
    {  7, 0x03e8, 0, 0x5e00 },
    {  7, 0x0019, 0, 0x5800 },
    {  7, 0x03e7, 0, 0x5a00 },
    {  7, 0x001a, 0, 0x5400 },
    {  7, 0x03e6, 0, 0x5600 },
    {  7, 0x001b, 0, 0x5000 },
    {  7, 0x03e5, 0, 0x5200 },
    {  7, 0x001c, 0, 0x4c00 },
    {  7, 0x03e4, 0, 0x4e00 },
    {  7, 0x001d, 0, 0x4800 },
    {  7, 0x03e3, 0, 0x4a00 },
    {  7, 0x001e, 0, 0x4400 },
    {  7, 0x03e2, 0, 0x4600 },
    {  7, 0x001f, 0, 0x4000 },
    {  7, 0x03e1, 0, 0x4200 },
    {  8, 0x0020, 0, 0x3000 },
    {  8, 0x03e0, 0, 0x3100 },
    {  8, 0x0021, 0, 0x2e00 },
    {  8, 0x03df, 0, 0x2f00 },
    {  8, 0x0022, 0, 0x2c00 },
    {  8, 0x03de, 0, 0x2d00 },
    {  8, 0x0023, 0, 0x2a00 },
    {  8, 0x03dd, 0, 0x2b00 },
    {  8, 0x0024, 0, 0x2800 },
    {  8, 0x03dc, 0, 0x2900 },
    {  8, 0x0025, 0, 0x2600 },
    {  8, 0x03db, 0, 0x2700 },
    {  8, 0x0026, 0, 0x2400 },
    {  8, 0x03da, 0, 0x2500 },
    {  8, 0x0027, 0, 0x2200 },
    {  8, 0x03d9, 0, 0x2300 },
    {  8, 0x0028, 0, 0x2000 },
    {  8, 0x03d8, 0, 0x2100 },
    {  8, 0x0408, 0, 0x3e00 },
    {  8, 0x07f8, 0, 0x3f00 },
    {  8, 0x0409, 0, 0x3c00 },
    {  8, 0x07f7, 0, 0x3d00 },
    {  8, 0x040a, 0, 0x3a00 },
    {  8, 0x07f6, 0, 0x3b00 },
    {  8, 0x040b, 0, 0x3800 },
    {  8, 0x07f5, 0, 0x3900 },
    {  8, 0x040c, 0, 0x3600 },
    {  8, 0x07f4, 0, 0x3700 },
    {  8, 0x040d, 0, 0x3400 },
    {  8, 0x07f3, 0, 0x3500 },
    {  8, 0x040e, 0, 0x3200 },
    {  8, 0x07f2, 0, 0x3300 },
    {  9, 0x040f, 0, 0x1300 },
    {  9, 0x07f1, 0, 0x1380 },
    {  9, 0x0410, 0, 0x1200 },
    {  9, 0x07f0, 0, 0x1280 },
    {  9, 0x0411, 0, 0x1100 },
    {  9, 0x07ef, 0, 0x1180 },
    {  9, 0x0412, 0, 0x1000 },
    {  9, 0x07ee, 0, 0x1080 },
    {  9, 0x1803, 0, 0x1400 },
    {  9, 0x1bfd, 0, 0x1480 },
    {  9, 0x2c02, 0, 0x1a00 },
    {  9, 0x2ffe, 0, 0x1a80 },
    {  9, 0x3002, 0, 0x1900 },
    {  9, 0x33fe, 0, 0x1980 },
    {  9, 0x3402, 0, 0x1800 },
    {  9, 0x37fe, 0, 0x1880 },
    {  9, 0x3802, 0, 0x1700 },
    {  9, 0x3bfe, 0, 0x1780 },
    {  9, 0x3c02, 0, 0x1600 },
    {  9, 0x3ffe, 0, 0x1680 },
    {  9, 0x4002, 0, 0x1500 },
    {  9, 0x43fe, 0, 0x1580 },
    {  9, 0x6c01, 0, 0x1f00 },
    {  9, 0x6fff, 0, 0x1f80 },
    {  9, 0x7001, 0, 0x1e00 },
    {  9, 0x73ff, 0, 0x1e80 },
    {  9, 0x7401, 0, 0x1d00 },
    {  9, 0x77ff, 0, 0x1d80 },
    {  9, 0x7801, 0, 0x1c00 },
    {  9, 0x7bff, 0, 0x1c80 },
    {  9, 0x7c01, 0, 0x1b00 },
    {  9, 0x7fff, 0, 0x1b80 },
};

static const int quanttbl[64] = {
    8, 16, 19, 22, 26, 27, 29, 34,
    16, 16, 22, 24, 27, 29, 34, 37,
    19, 22, 26, 27, 29, 34, 34, 38,
    22, 22, 26, 27, 29, 34, 37, 40,
    22, 26, 27, 29, 32, 35, 40, 48,
    26, 27, 29, 32, 35, 40, 48, 58,
    26, 27, 29, 34, 38, 46, 56, 69,
    27, 29, 35, 38, 46, 56, 69, 83,
};

static int idctprescale[64] = {
    0x2000, 0x1712, 0x187e, 0x1b37, 0x2000, 0x28ba, 0x3b21, 0x73fc,
    0x1712, 0x10a2, 0x11a8, 0x139f, 0x1712, 0x1d5d, 0x2aa1, 0x539f,
    0x187e, 0x11a8, 0x12bf, 0x14d4, 0x187e, 0x1f2c, 0x2d41, 0x58c5,
    0x1b37, 0x139f, 0x14d4, 0x1725, 0x1b37, 0x22a3, 0x3249, 0x62a3,
    0x2000, 0x1712, 0x187e, 0x1b37, 0x2000, 0x28ba, 0x3b21, 0x73fc,
    0x28ba, 0x1d5d, 0x1f2c, 0x22a3, 0x28ba, 0x33d6, 0x4b42, 0x939f,
    0x3b21, 0x2aa1, 0x2d41, 0x3249, 0x3b21, 0x4b42, 0x6d41, 0xd650,
    0x73fc, 0x539f, 0x58c5, 0x62a3, 0x73fc, 0x939f, 0xd650, 0x1a463,
};

// Build the coefficient lookups once and prepare the signed sample clipping table.
static void madinit()
{
    for (int sample = -256; sample < 255; ++sample) {
        int clipped = sample;
        if (sample < -128)
            clipped = -128;
        else if (sample > 127)
            clipped = 127;
        clipbiastbl[sample & 511] = clipped - 128;
    }

    madvlctbl1[0] = 0x0f;
    for (int i = 1; i < 8; ++i)
        madvlctbl1[i] = 0x1f;
    for (int i = 15; i >= 8; --i)
        madvlctbl1[i] = 0x2f;
    for (int i = 383; i >= 256; --i)
        madvlctbl1[i] = 0x3f;

    for (int i = 1; i < 95; ++i) {
        int length = encodetbl1[i].mLength;
        unsigned int runLevel = encodetbl1[i].mRunLevel;
        int code = encodetbl1[i].mCode;
        int value = (runLevel << 22) | ((runLevel & 0xfc00) << 6);
        if (code & 0xfc00) {
            int count = 1 << (9 - length);
            for (int n = 0; n < count; ++n)
                madvlctbl1[(code >> 7) + n] = value | length;
        } else {
            int count = 1 << (14 - length);
            for (int n = 0; n < count; ++n)
                madvlctbl3[(code >> 2) + n] = value | (length - 6);
        }
    }

    for (int i = 0; i < 128; ++i) {
        int length = encodetbl2[i].mLength;
        unsigned int runLevel = encodetbl2[i].mRunLevel;
        int code = encodetbl2[i].mCode;
        int value = (runLevel << 22) | ((runLevel & 0xfc00) << 6);
        if (!(code & 0x8000)) {
            int count = 1 << (9 - length);
            for (int n = 0; n < count; ++n)
                madvlctbl2[(code >> 7) + n] = value | (length - 1);
        } else {
            int count = 1 << (6 - length);
            for (int n = 0; n < count; ++n)
                madvlctbl3[(code >> 10) + n] = value | (length + 2);
        }
    }

    for (int i = 0; i < 32; ++i)
        deltatable[i] = 1;
    for (int i = 0; i < 16; ++i) {
        deltatable[32 + i] = ((unsigned int)(i + 1) << 22) | 6;
        deltatable[48 + i] = ((unsigned int)(i - 16) << 22) | 6;
    }
    initflag = 1;
}

// Decode a signed DC delta and consume the codeword that produced it.
static int getdelta()
{
    int code = deltatable[madshiftreg >> 26];
    discardbits(code & 0xff);
    return code >> 22;
}

// Fill a block with its decoded DC level when all AC coefficients are zero.
void dcblock(int* samples, int stride)
{
    for (int row = 0; row < 8; ++row) {
        samples[0] = idctinput[0];
        samples[1] = idctinput[0];
        samples[2] = idctinput[0];
        samples[3] = idctinput[0];
        samples[4] = idctinput[0];
        samples[5] = idctinput[0];
        samples[6] = idctinput[0];
        samples[7] = idctinput[0];
        samples += stride;
    }
}

// Load a prediction block into the signed fixed-point reconstruction buffer.
void getluma(const unsigned char* source, int stride, int* samples, int bias)
{
    for (int row = 0; row < 8; ++row) {
        samples[0] = (unsigned int)(source[0] + bias) << 16;
        samples[1] = (unsigned int)(source[1] + bias) << 16;
        samples[2] = (unsigned int)(source[2] + bias) << 16;
        samples[3] = (unsigned int)(source[3] + bias) << 16;
        samples[4] = (unsigned int)(source[4] + bias) << 16;
        samples[5] = (unsigned int)(source[5] + bias) << 16;
        samples[6] = (unsigned int)(source[6] + bias) << 16;
        samples[7] = (unsigned int)(source[7] + bias) << 16;
        source += stride;
        samples += 16;
    }
}

// Load a prediction block into the signed fixed-point reconstruction buffer.
void getchroma(const unsigned char* source, int stride, int* samples, int bias)
{
    for (int row = 0; row < 8; ++row) {
        samples[0] = (unsigned int)(source[0] + bias) << 16;
        samples[1] = (unsigned int)(source[1] + bias) << 16;
        samples[2] = (unsigned int)(source[2] + bias) << 16;
        samples[3] = (unsigned int)(source[3] + bias) << 16;
        samples[4] = (unsigned int)(source[4] + bias) << 16;
        samples[5] = (unsigned int)(source[5] + bias) << 16;
        samples[6] = (unsigned int)(source[6] + bias) << 16;
        samples[7] = (unsigned int)(source[7] + bias) << 16;
        source += stride;
        samples += 8;
    }
}

// Store a clipped 16 by 16 luma block in the output plane.
void setluma(const int* samples, unsigned char* destination, int stride)
{
    for (int row = 0; row < 16; ++row) {
        destination[0] = clipbiastbl[(samples[0] >> 16) & 0x1ff];
        destination[1] = clipbiastbl[(samples[1] >> 16) & 0x1ff];
        destination[2] = clipbiastbl[(samples[2] >> 16) & 0x1ff];
        destination[3] = clipbiastbl[(samples[3] >> 16) & 0x1ff];
        destination[4] = clipbiastbl[(samples[4] >> 16) & 0x1ff];
        destination[5] = clipbiastbl[(samples[5] >> 16) & 0x1ff];
        destination[6] = clipbiastbl[(samples[6] >> 16) & 0x1ff];
        destination[7] = clipbiastbl[(samples[7] >> 16) & 0x1ff];
        destination[8] = clipbiastbl[(samples[8] >> 16) & 0x1ff];
        destination[9] = clipbiastbl[(samples[9] >> 16) & 0x1ff];
        destination[10] = clipbiastbl[(samples[10] >> 16) & 0x1ff];
        destination[11] = clipbiastbl[(samples[11] >> 16) & 0x1ff];
        destination[12] = clipbiastbl[(samples[12] >> 16) & 0x1ff];
        destination[13] = clipbiastbl[(samples[13] >> 16) & 0x1ff];
        destination[14] = clipbiastbl[(samples[14] >> 16) & 0x1ff];
        destination[15] = clipbiastbl[(samples[15] >> 16) & 0x1ff];
        samples += 16;
        destination += stride;
    }
}

// Store a clipped 8 by 8 chroma block in the output plane.
void setchroma(const int* samples, unsigned char* destination, int stride)
{
    for (int row = 0; row < 8; ++row) {
        destination[0] = clipbiastbl[(samples[0] >> 16) & 0x1ff];
        destination[1] = clipbiastbl[(samples[1] >> 16) & 0x1ff];
        destination[2] = clipbiastbl[(samples[2] >> 16) & 0x1ff];
        destination[3] = clipbiastbl[(samples[3] >> 16) & 0x1ff];
        destination[4] = clipbiastbl[(samples[4] >> 16) & 0x1ff];
        destination[5] = clipbiastbl[(samples[5] >> 16) & 0x1ff];
        destination[6] = clipbiastbl[(samples[6] >> 16) & 0x1ff];
        destination[7] = clipbiastbl[(samples[7] >> 16) & 0x1ff];
        samples += 8;
        destination += stride;
    }
}

// Initialize the bit reader and scale the transform coefficients for a new picture.
void MAD_initdecode(const unsigned short* data, int frame, int quant)
{
    if (!initflag)
        madinit();

    const unsigned char* bytes = (const unsigned char*)data;
    madshiftreg = (((unsigned int)bytes[1] << 8) | bytes[0]) << 16 |
                  ((unsigned int)bytes[3] << 8) | bytes[2];
    madbitcount = 32;
    motionframe = frame;
    maddataptr = bytes + 4;

    madquant[0] = fixedmult(quanttbl[0] << 16, idctprescale[0]);
    for (int i = 1; i < 64; ++i)
        madquant[i] = fixedmult(quant * quanttbl[i] * 8192, idctprescale[i]);
}
