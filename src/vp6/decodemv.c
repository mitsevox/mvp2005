#include "criticalpath.h"
#include "decodemv.h"
#include "dframer.h"

const unsigned char VP6_MvUpdateProbs[2][17] = {
    {
        237, 246, 253, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 250, 250,
        252
    },
    {
        231, 243, 245, 253, 254, 254, 254, 254, 254, 254, 254, 254, 254, 254, 251, 251,
        254
    }
};

const unsigned char kMvIsShortDefaults[2] = {162, 164};

const unsigned char DefaultMvShortProbs[2][7] = {
    {225, 146, 172, 147, 214,  39, 156},
    {204, 170, 119, 235, 140, 230, 228}
};

const unsigned char kMvSignDefaults[2] = {128, 128};

const unsigned char DefaultMvLongProbs[2][8] = {
    {247, 210, 135,  68, 138, 220, 239, 246},
    {244, 184, 201,  44, 173, 221, 239, 253}
};

// Apply compressed probability updates to both components of the motion vector. The stream sends seven bits of each new
// probability; 0 stands for 1, the lowest one.
void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, int frameType)
{
    int component;
    unsigned int update; // The place in the component's row of odds.

    for (component = 0; component < 2; ++component) {
        if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[component][0])) {
            pbi->mvShortProbability[component] = VP6_bitread(&pbi->br, 7) << 1;
            if (pbi->mvShortProbability[component] == 0)
                pbi->mvShortProbability[component] = 1;
        }
        if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[component][1])) {
            pbi->mvSignProbability[component] = VP6_bitread(&pbi->br, 7) << 1;
            if (pbi->mvSignProbability[component] == 0)
                pbi->mvSignProbability[component] = 1;
        }
    }

    for (component = 0; component < 2; ++component) {
        unsigned int node;

        update = 2;
        for (node = 0; node < 7; ++node) {
            if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[component][update++])) {
                pbi->mvShortTreeProbability[component][node] = VP6_bitread(&pbi->br, 7) << 1;
                if (pbi->mvShortTreeProbability[component][node] == 0)
                    pbi->mvShortTreeProbability[component][node] = 1;
            }
        }
    }

    for (component = 0; component < 2; ++component) {
        unsigned int bit;

        update = 9;
        for (bit = 0; bit < 8; ++bit) {
            if (VP6_DecodeBool(&pbi->br, VP6_MvUpdateProbs[component][update++])) {
                pbi->mvLongBitProbability[component][bit] = VP6_bitread(&pbi->br, 7) << 1;
                if (pbi->mvLongBitProbability[component][bit] == 0)
                    pbi->mvLongBitProbability[component][bit] = 1;
            }
        }
    }

    // FAKEMATCH: never true. It keeps the compiler from moving instructions across the calls.
    if (update * 2 & 1)
        update = 0;
}
