#include "criticalpath.h"
#include "dframer.h"
#include "frameini.h"
#include <string.h>

// Assemble a frame-header word without making an alignment assumption about the stream.
#define HEADER_WORD(p) (((unsigned int)(p)[0] << 24) + ((unsigned int)(p)[1] << 16) + \
    ((unsigned int)(p)[2] << 8) + (p)[3])

// Read a fixed-width field from successive equal-probability decisions.
inline unsigned int VP6_bitread(BOOL_CODER *br, int bits)
{
    unsigned int value = 0;
    int bit;
    for (bit = bits - 1; bit >= 0; --bit) {
        value |= VP6_DecodeBool128(br) << bit;
    }
    return value;
}

// Prime the frame-header reader with the first word.
void InitHeaderBuffer(HEADER_BUFFER *header, const unsigned char *buffer)
{
    header->buffer = buffer;
    header->value = HEADER_WORD(buffer);
    header->bitsRemaining = 32;
    header->offset = 4;
}

// Consume the requested high bits and carry an incomplete word across a refill.
unsigned int ReadHeaderBits(HEADER_BUFFER *header, unsigned int bits)
{
    unsigned int result = 0;
    const unsigned char *buffer = header->buffer;
    unsigned int offset = header->offset;
    unsigned int remaining = header->bitsRemaining;
    unsigned int value = header->value;
    const unsigned char *next = buffer + offset;

    if (remaining < bits) {
        // With nothing left in the old word this shifts by 32, which the processor turns into zero.
        result = value >> (32 - remaining);
        value = HEADER_WORD(next);
        bits -= remaining;
        result <<= bits;
        offset += 4;
        remaining = 32;
    }
    result |= value >> (32 - bits);
    header->value = value << bits;
    header->bitsRemaining = remaining - bits;
    header->offset = offset;
    return result;
}

// Read a frame's header: the quality level and the coding tools it uses, and on a key frame the picture
// size, how far to stretch it on screen, and the motion filter. Returns 0 for an unknown stream version.
int LoadFrameHeader(PB_INSTANCE *pbi)
{
    unsigned char qIndex;
    HEADER_BUFFER *header = &pbi->header;

    pbi->frameType = ReadHeaderBits(header, 1);
    qIndex = ReadHeaderBits(header, 6);
    pbi->separateCoefficients = (unsigned char)ReadHeaderBits(header, 1);

    if (pbi->frameType == 0) {
        unsigned int verticalFragments, horizontalFragments;
        unsigned int outputVerticalFragments, outputHorizontalFragments;
        int oldWidth, oldHeight, newWidth, newHeight;

        pbi->version = ReadHeaderBits(header, 5);
        pbi->profile = ReadHeaderBits(header, 2);
        if (pbi->version > 7)
            return 0;

        VP6_InitQTables(pbi->quantizer, pbi->version);
        pbi->config.interlaced = (unsigned char)ReadHeaderBits(header, 1);

        // The coefficients start in a second part of the frame, at the offset that follows.
        if (pbi->separateCoefficients || pbi->profile == 0) {
            VP6_StartDecode(&pbi->br, pbi->header.buffer + 4);
            pbi->coefficientOffset = ReadHeaderBits(header, 16);
        } else {
            VP6_StartDecode(&pbi->br, pbi->header.buffer + 2);
        }

        SetPPInterlacedMode(pbi->postProc, pbi->config.interlaced);
        if (pbi->config.interlaced)
            SetDeInterlaceMode(pbi->postProc, pbi->deInterlace);

        // Sizes are sent in macroblocks of two 8-pixel blocks: first the coded size, then the size on screen.
        verticalFragments = 2 * (unsigned char)VP6_bitread(&pbi->br, 8);
        horizontalFragments = 2 * (unsigned char)VP6_bitread(&pbi->br, 8);
        outputVerticalFragments = 2 * (unsigned char)VP6_bitread(&pbi->br, 8);
        outputHorizontalFragments = 2 * (unsigned char)VP6_bitread(&pbi->br, 8);

        if (pbi->config.horizontalRatio == 0)
            pbi->config.horizontalRatio = 1;
        if (pbi->config.verticalRatio == 0)
            pbi->config.verticalRatio = 1;

        pbi->config.scaledWidth = outputHorizontalFragments * 8;
        pbi->config.scaledHeight = outputVerticalFragments * 8;
        oldWidth = pbi->config.horizontalScale * pbi->yBlocksAcross * 8 / pbi->config.horizontalRatio;
        oldHeight = pbi->config.verticalScale * pbi->yBlocksDown * 8 / pbi->config.verticalRatio;

        // Pick the smallest supported stretch that reaches the size on screen: none, 5/4, 5/3 or 2.
        if (verticalFragments >= outputVerticalFragments) {
            pbi->config.verticalScale = 1;
            pbi->config.verticalRatio = 1;
        } else if (5 * verticalFragments >= 4 * outputVerticalFragments) {
            pbi->config.verticalScale = 5;
            pbi->config.verticalRatio = 4;
        } else if (5 * verticalFragments >= 3 * outputVerticalFragments) {
            pbi->config.verticalScale = 5;
            pbi->config.verticalRatio = 3;
        } else {
            pbi->config.verticalScale = 2;
            pbi->config.verticalRatio = 1;
        }

        if (horizontalFragments >= outputHorizontalFragments) {
            pbi->config.horizontalScale = 1;
            pbi->config.horizontalRatio = 1;
        } else if (5 * horizontalFragments >= 4 * outputHorizontalFragments) {
            pbi->config.horizontalScale = 5;
            pbi->config.horizontalRatio = 4;
        } else if (5 * horizontalFragments >= 3 * outputHorizontalFragments) {
            pbi->config.horizontalScale = 5;
            pbi->config.horizontalRatio = 3;
        } else {
            pbi->config.horizontalScale = 2;
            pbi->config.horizontalRatio = 1;
        }

        newWidth = pbi->config.horizontalScale * horizontalFragments * 8 / pbi->config.horizontalRatio;
        newHeight = pbi->config.verticalScale * verticalFragments * 8 / pbi->config.verticalRatio;
        pbi->scaledWidth = newWidth;
        pbi->scaledHeight = newHeight;

        pbi->config.scaleMode = VP6_bitread(&pbi->br, 2);

        if (verticalFragments != pbi->yBlocksDown || horizontalFragments != pbi->yBlocksAcross) {
            pbi->config.width = horizontalFragments * 8;
            pbi->config.height = verticalFragments * 8;
            VP6_InitFrameDetails(pbi);
        }

        // Start the scaled picture out black again when its size changes.
        if (pbi->unknownBuffer264 && (oldWidth != newWidth || oldHeight != newHeight)) {
            memset(pbi->unknownBuffer264, 0, (pbi->outputWidth + 32) * (pbi->outputHeight + 32));
            memset(pbi->unknownBuffer264 + (pbi->outputWidth + 32) * (pbi->outputHeight + 32), 128,
                   (pbi->outputWidth + 32) * (pbi->outputHeight + 32) / 2);
        }

        // Motion filter: 2 decides block by block against the two limits, 1 is always on, 0 is off.
        if (pbi->profile) {
            if (VP6_DecodeBool(&pbi->br, 128)) {
                pbi->filterMode = 2;
                pbi->filterVarianceLimit = VP6_bitread(&pbi->br, 5) << 5;
                pbi->filterMotionLimit = VP6_bitread(&pbi->br, 3);
            } else if (VP6_DecodeBool(&pbi->br, 128)) {
                pbi->filterMode = 1;
            } else {
                pbi->filterMode = 0;
            }
        }
    } else {
        if (pbi->separateCoefficients || pbi->profile == 0) {
            VP6_StartDecode(&pbi->br, pbi->header.buffer + 3);
            pbi->coefficientOffset = ReadHeaderBits(header, 16);
        } else {
            VP6_StartDecode(&pbi->br, pbi->header.buffer + 1);
        }

        pbi->refreshGolden = VP6_DecodeBool(&pbi->br, 128);
        if (pbi->profile) {
            pbi->filterType = VP6_DecodeBool(&pbi->br, 128);
            if (pbi->filterType)
                pbi->filterType = (pbi->filterType << 1) | VP6_DecodeBool(&pbi->br, 128);
        }
    }

    pbi->useHuffman = VP6_DecodeBool(&pbi->br, 128);
    pbi->quantizer->frameQIndex = qIndex;
    pbi->quantizer->frameQScale = pbi->quantizer->acScale.values[qIndex];
    VP6_UpdateQ(pbi->quantizer, pbi->version);
    return 1;
}

// Reject frames whose header cannot initialize the decoder for playback.
int VP6_LoadFrame(PB_INSTANCE *pbi)
{
    int result = 1;
    if (!LoadFrameHeader(pbi)) {
        result = 0;
    }
    return result;
}
