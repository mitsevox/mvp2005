#include "quantize.h"

// This decoder backend supplies no processor-frequency estimate.
unsigned int VP6_GetProcessorFrequency(void)
{
    return 0;
}

// Select the generic coefficient index builder for this decoder backend.
void VP6_DMachineSpecificConfig(void)
{
    VP6_BuildQuantIndex = VP6_BuildQuantIndex_Generic;
}
