#include "vp6decoder.h"
#include "frameini.h"
#include "dframer.h"
#include "duck_mem.h"
#include <dolphin/os/OSFastCast.h>
#include <stdio.h>
#include <string.h>

// The number of the frame being decoded.
int CurrentFrame = 0;

// Give a newly allocated decoder the requested initial and output dimensions.
int VP6_StartDecoder(PB_INSTANCE **pbi, unsigned int width, unsigned int height)
{
    *pbi = VP6_CreatePBInstance();
    (*pbi)->scaledWidth = width;
    (*pbi)->scaledHeight = height;
    (*pbi)->outputWidth = width;
    (*pbi)->outputHeight = height;
    (*pbi)->config.width = width;
    (*pbi)->config.height = height;
    (*pbi)->postProc = CreatePostProcInstance(&(*pbi)->config);
    (*pbi)->quantizer = VP6_CreateQuantizer();
    (*pbi)->processorFrequency = CPUFrequency;
    if (!VP6_InitFrameDetails(*pbi)) {
        VP6_DeletePBInstance(pbi);
        return 0;
    }
    (*pbi)->quantizer->lastQScale = 0;
    VP6_InitialiseConfiguration(*pbi);
    return 1;
}

// Set playback filtering controls or replace both prediction reference frames.
void VP6_SetPbParam(PB_INSTANCE *pbi, unsigned int command, unsigned long parameter)
{
    switch (command) {
    case PBC_SET_CPU_FREE:
        pbi->cpuFree = parameter;
        pbi->postProcessLevel = 0;
        break;
    case PBC_SET_ADD_NOISE:
        pbi->addNoise = parameter;
        SetAddNoiseMode(pbi->postProc, parameter);
        break;
    case PBC_SET_REFERENCE_FRAME:
        CopyFrame(pbi->postProc, (const VP6_YUV_BUFFER *)parameter, pbi->lastFrame);
        CopyFrame(pbi->postProc, (const VP6_YUV_BUFFER *)parameter, pbi->goldenFrame);
        break;
    case PBC_SET_POSTPROCESSING_LEVEL:
        if (parameter == 9) {
            VP6_SetPbParam(pbi, PBC_SET_CPU_FREE, 70);
        } else {
            pbi->postProcessLevel = parameter;
            pbi->cpuFree = 0;
        }
        break;
    case PBC_SET_DEINTERLACE:
        pbi->deInterlace = parameter;
        break;
    case PBC_SET_BLACK_CLAMP:
        pbi->blackClamp = parameter;
        break;
    case PBC_SET_WHITE_CLAMP:
        pbi->whiteClamp = parameter;
        break;
    }
}

// Hand the caller the current picture: filtered when postprocessing is on, and scaled or centered
// when the stream is smaller than the size it asks to be shown at.
void VP6_GetYUVConfig(PB_INSTANCE *pbi, VP6_YUV_BUFFER *picture)
{
    if (pbi->postProcessLevel || (pbi->config.interlaced && pbi->deInterlace)) {
        if (pbi->postprocessFrame == 0) {
            unsigned int bufferBytes = pbi->yBorderedBytes + 2 * pbi->uvBorderedBytes + 32;

            pbi->postprocessFrameAllocation = duck_malloc(pbi->config.yPitch + bufferBytes, 0);
            pbi->postprocessFrame = (unsigned char *)ALIGN32(pbi->postprocessFrameAllocation);
            AllocatePostProcBuffers(pbi->postProc);
        }
        PostProcess(pbi->postProc, pbi->version, pbi->frameType, pbi->postProcessLevel, pbi->averageQIndex,
                    pbi->lastFrame, pbi->postprocessFrame, (const unsigned char *)pbi->blockWordTable,
                    sizeof(*pbi->blockWordTable), 1);
        if (pbi->blackClamp) {
            ClampLevels(pbi->postProc, pbi->blackClamp, pbi->whiteClamp, pbi->postprocessFrame,
                         pbi->postprocessFrame);
        }
    }

    if (pbi->config.width < pbi->outputWidth || pbi->config.height < pbi->outputHeight) {
        picture->yWidth = pbi->outputWidth + 32;
        picture->yHeight = pbi->outputHeight + 32;
        picture->yStride = picture->yWidth;
        picture->uvWidth = picture->yWidth / 2;
        picture->uvHeight = picture->yHeight / 2;
        picture->uvStride = picture->uvWidth;
        picture->yBuffer = pbi->unknownBuffer264;
        picture->uBuffer = pbi->unknownBuffer264 + picture->yWidth * picture->yHeight;
        picture->vBuffer = pbi->unknownBuffer264 + picture->yWidth * picture->yHeight +
                           picture->uvWidth * picture->uvHeight;
        picture->pictureBuffer = pbi->unknownBuffer264;

        if (pbi->postProcessLevel) {
            ScaleOrCenter(pbi->postProc, pbi->postprocessFrame, picture);
        } else {
            ScaleOrCenter(pbi->postProc, pbi->lastFrame, picture);
        }

        picture->yBuffer += (picture->yHeight - pbi->outputHeight) / 2 * picture->yStride +
                            (picture->yWidth - pbi->outputWidth) / 2;
        picture->yWidth = pbi->outputWidth;
        picture->yHeight = pbi->outputHeight;
        picture->uBuffer += (picture->uvHeight - pbi->outputHeight / 2) / 2 * picture->uvStride +
                            (picture->uvWidth - pbi->outputWidth / 2) / 2;
        picture->vBuffer += (picture->uvHeight - pbi->outputHeight / 2) / 2 * picture->uvStride +
                            (picture->uvWidth - pbi->outputWidth / 2) / 2;
        picture->uvWidth = pbi->outputWidth / 2;
        picture->uvHeight = pbi->outputHeight / 2;
    } else {
        picture->yWidth = pbi->config.width;
        picture->yHeight = pbi->config.height;
        picture->yStride = pbi->config.yPitch;
        picture->uvWidth = pbi->config.width / 2;
        picture->uvHeight = pbi->config.height / 2;
        picture->uvStride = pbi->config.uvPitch;

        if (pbi->postProcessLevel || (pbi->config.interlaced && pbi->deInterlace)) {
            picture->yBuffer = pbi->postprocessFrame + (pbi->yBorderedOffset + pbi->config.yPitch * 48 + 48);
            picture->uBuffer = pbi->postprocessFrame + (pbi->uBorderedOffset + pbi->config.uvPitch * 24 + 24);
            picture->vBuffer = pbi->postprocessFrame + (pbi->vBorderedOffset + pbi->config.uvPitch * 24 + 24);
            picture->pictureBuffer = pbi->postprocessFrame + pbi->yBorderedOffset;
        } else {
            picture->yBuffer = pbi->lastFrame + (pbi->yBorderedOffset + pbi->config.yPitch * 48 + 48);
            picture->uBuffer = pbi->lastFrame + (pbi->uBorderedOffset + pbi->config.uvPitch * 24 + 24);
            picture->vBuffer = pbi->lastFrame + (pbi->vBorderedOffset + pbi->config.uvPitch * 24 + 24);
            picture->pictureBuffer = pbi->lastFrame + pbi->yBorderedOffset;
        }
    }
}

// Decode one compressed frame, make it the new last frame and log any frame that reads past its end.
int VP6_DecodeFrameToYUV_internal(PB_INSTANCE *pbi, const unsigned char *data, unsigned int bytes,
                                  unsigned int width, unsigned int height)
{
    unsigned char *frame;

    pbi->frameBytes = bytes;
    InitHeaderBuffer(&pbi->header, data);
    if (!VP6_LoadFrame(pbi)) {
        return -1;
    }

    // The coefficients can have a partition of their own, coded either way.
    if (pbi->separateCoefficients || pbi->profile == 0) {
        if (pbi->useHuffman) {
            pbi->coefficientBits.bitsRemaining = 0;
            pbi->coefficientBits.bits = 0;
            pbi->coefficientBits.position = data + pbi->coefficientOffset;
        } else {
            VP6_StartDecode(&pbi->coefficientBr, data + pbi->coefficientOffset);
        }
    }
    VP6_DecodeFrameMbs(pbi);

    frame = pbi->currentFrame;
    pbi->currentFrame = pbi->lastFrame;
    pbi->lastFrame = frame;
    UpdateUMVBorder(pbi->postProc, pbi->lastFrame);

    if (pbi->frameType == 0 || pbi->refreshGolden) {
        memcpy(pbi->goldenFrame, pbi->lastFrame, pbi->yBorderedBytes + 2 * pbi->uvBorderedBytes);
    }

    if (pbi->frameType == 0) {
        pbi->averageQIndex = pbi->quantizer->frameQIndex;
    } else {
        pbi->averageQIndex = (2 + 3 * pbi->averageQIndex + pbi->quantizer->frameQIndex) / 4;
    }

    if (pbi->br.pos > pbi->frameBytes) {
        FILE *file = fopen("badframes.stt", "a");
        fprintf(file, "%8d %8d %8d \n", CurrentFrame, pbi->br.pos, pbi->frameBytes);
        fclose(file);
    }
    ++CurrentFrame;
    return 0;
}

// Give the decoder the quantized load and store scales it needs and put the caller's back afterwards.
int VP6_DecodeFrameToYUV(PB_INSTANCE *pbi, const unsigned char *data, unsigned int bytes,
                         unsigned int width, unsigned int height)
{
    unsigned int saved[5];
    int result;

    asm("mfspr %0, 914" : "=b"(saved[0]));
    asm("mfspr %0, 915" : "=b"(saved[1]));
    asm("mfspr %0, 916" : "=b"(saved[2]));
    asm("mfspr %0, 917" : "=b"(saved[3]));
    asm("mfspr %0, 918" : "=b"(saved[4]));
    OSInitFastCast();
    asm("mtspr 918, %0" : : "b"(0x39053905));

    result = VP6_DecodeFrameToYUV_internal(pbi, data, bytes, width, height);

    asm("mtspr 918, %0" : : "b"(saved[4]));
    asm("mtspr 917, %0" : : "b"(saved[3]));
    asm("mtspr 916, %0" : : "b"(saved[2]));
    asm("mtspr 915, %0" : : "b"(saved[1]));
    asm("mtspr 914, %0" : : "b"(saved[0]));
    return result;
}

// Release playback state, including the decoded frames and fragment buffers.
int VP6_StopDecoder(PB_INSTANCE **pbi)
{
    if (*pbi != 0) {
        VP6_DeleteQuantizer(&(*pbi)->quantizer);
        DeletePostProcInstance(&(*pbi)->postProc);
        VP6_DeleteFragmentInfo(*pbi);
        VP6_DeleteFrameInfo(*pbi);
        VP6_DeletePBInstance(pbi);
    }
    return 1;
}
