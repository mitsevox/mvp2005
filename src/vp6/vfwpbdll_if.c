#include "vp6decoder.h"
#include "frameini.h"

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
    (*pbi)->processorFrequency = lbl_806EF39C;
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
