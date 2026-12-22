#include "tokenentropy.h"

// Each token/context pair has a slope and an intercept for the DC probability.
extern const int lbl_8060918C[5][3][2];

// Derive the DC token probabilities for each combination of neighboring blocks.
void VP6_ConfigureContexts(PB_INSTANCE *pbi)
{
    unsigned int plane, context, token;

    for (plane = 0; plane < 2; ++plane) {
        for (context = 0; context < 3; ++context) {
            for (token = 0; token < 5; ++token) {
                int probability = ((pbi->dcProbability[plane][token] * lbl_8060918C[token][context][0] + 128) >> 8)
                    + lbl_8060918C[token][context][1];
                if (probability > 255) {
                    probability = 255;
                }
                probability = probability >= 1 ? probability : 1;
                pbi->dcContextProbability[plane][context][token] = probability;
            }
        }
    }
}
