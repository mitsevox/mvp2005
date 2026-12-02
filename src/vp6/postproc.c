#include "postproc.h"
#include <math.h>

// Record whether the incoming pictures contain interlaced fields.
void SetPPInterlacedMode(POSTPROC_INSTANCE *postProc, int interlaced)
{
    postProc->interlaced = interlaced;
}

// Select whether to filter interlaced fields into a progressive picture.
void SetDeInterlaceMode(POSTPROC_INSTANCE *postProc, int enabled)
{
    postProc->deInterlace = enabled;
}

// Select whether postprocessing adds noise to the picture.
void SetAddNoiseMode(POSTPROC_INSTANCE *postProc, int enabled)
{
    postProc->addNoise = enabled;
}

// Carry forward the previous quantizer index for fragments that were skipped.
void UpdateFragQIndex(POSTPROC_INSTANCE *postProc)
{
    unsigned int i;
    int frameQIndex = postProc->frameQIndex;
    for (i = 0; i < postProc->fragmentCount; ++i) {
        if (postProc->fragmentInfo[i * postProc->fragmentInfoStride] & postProc->codedMask) {
            postProc->fragmentQIndex[i] = frameQIndex;
        }
    }
}

// Weight a noise sample by its distance from the distribution's mean.
double gaussian(double sigma, double mean, double sample)
{
    double distance = sample - mean;
    double weight = exp(-distance * distance / (2.0 * sigma * sigma));
    double normalization = 1.0 / (sigma * sqrt(6.2831853));
    return normalization * weight;
}
