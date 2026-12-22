#include "criticalpath.h"
#include "decodemv.h"
#include "dframer.h"

// Apply compressed probability updates to both components of the motion vector.
void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, int frameType)
{
    int component;
    unsigned int bit;
    unsigned int probability;

    for (component = 0; component < 2; ++component) {
        if (VP6_DecodeBool(&pbi->br, lbl_80608A88[component][0])) {
            probability = VP6_bitread(&pbi->br, 7) * 2;
            pbi->mvShortProbability[component] = probability;
            if ((unsigned char)probability == 0)
                pbi->mvShortProbability[component] = 1;
        }
        if (VP6_DecodeBool(&pbi->br, lbl_80608A88[component][1])) {
            probability = VP6_bitread(&pbi->br, 7) * 2;
            pbi->mvSignProbability[component] = probability;
            if ((unsigned char)probability == 0)
                pbi->mvSignProbability[component] = 1;
        }
    }

    for (component = 0; component < 2; ++component) {
        for (bit = 0; bit < 7; ++bit) {
            if (VP6_DecodeBool(&pbi->br, lbl_80608A88[component][bit + 2])) {
                probability = VP6_bitread(&pbi->br, 7) * 2;
                pbi->mvShortTreeProbability[component][bit] = probability;
                if ((unsigned char)probability == 0)
                    pbi->mvShortTreeProbability[component][bit] = 1;
            }
        }
    }

    for (component = 0; component < 2; ++component) {
        for (bit = 0; bit < 8; ++bit) {
            if (VP6_DecodeBool(&pbi->br, lbl_80608A88[component][bit + 9])) {
                probability = VP6_bitread(&pbi->br, 7) * 2;
                pbi->mvLongBitProbability[component][bit] = probability;
                if ((unsigned char)probability == 0)
                    pbi->mvLongBitProbability[component][bit] = 1;
            }
        }
    }
}
