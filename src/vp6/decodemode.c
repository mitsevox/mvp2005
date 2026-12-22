#include "criticalpath.h"
#include "decodemode.h"
#include "dframer.h"

extern const unsigned char lbl_80608678[3][16][10][2];

// Turn each context's mode frequencies into the branch probabilities of the decoding tree. The first
// branch asks whether the mode repeats, so the previous mode is left out of the tree's own counts.
void VP6_BuildModeTree(PB_INSTANCE *pbi)
{
    int lastMode, type, mode;
    unsigned int counts[10];
    int total;

    for (lastMode = 0; lastMode < 10; ++lastMode) {
        for (type = 0; type < 3; ++type) {
            total = 0;
            for (mode = 0; mode < 10; ++mode) {
                if (lastMode == mode)
                    counts[mode] = 0;
                else
                    counts[mode] = pbi->modeProbability[type][0][mode] * 100;
                total += counts[mode];
            }

            pbi->sameModeProbability[type][lastMode] =
                255 - 255 * pbi->modeProbability[type][1][lastMode] /
                          (1 + pbi->modeProbability[type][1][lastMode] + pbi->modeProbability[type][0][lastMode]);

            pbi->modeTreeProbability[type][lastMode][0] =
                1 + 255 * (counts[0] + counts[2] + counts[3] + counts[4]) / (1 + total);
            pbi->modeTreeProbability[type][lastMode][1] =
                1 + 255 * (counts[0] + counts[2]) / (1 + counts[0] + counts[2] + counts[3] + counts[4]);
            pbi->modeTreeProbability[type][lastMode][2] =
                1 + 255 * (counts[1] + counts[7]) /
                        (1 + counts[1] + counts[7] + counts[5] + counts[6] + counts[8] + counts[9]);
            pbi->modeTreeProbability[type][lastMode][3] = 1 + 255 * counts[0] / (1 + counts[0] + counts[2]);
            pbi->modeTreeProbability[type][lastMode][4] = 1 + 255 * counts[3] / (1 + counts[3] + counts[4]);
            pbi->modeTreeProbability[type][lastMode][5] = 1 + 255 * counts[1] / (1 + counts[1] + counts[7]);
            pbi->modeTreeProbability[type][lastMode][6] =
                1 + 255 * (counts[5] + counts[6]) / (1 + counts[5] + counts[6] + counts[8] + counts[9]);
            pbi->modeTreeProbability[type][lastMode][7] = 1 + 255 * counts[5] / (1 + counts[5] + counts[6]);
            pbi->modeTreeProbability[type][lastMode][8] = 1 + 255 * counts[8] / (1 + counts[8] + counts[9]);
        }
    }
}

// The optional mode-probability adjustment is signed and quantized in steps of four.
int VP6_decodeModeDiff(PB_INSTANCE *pbi)
{
    BOOL_CODER *br = &pbi->br;
    int sign;

    if (VP6_DecodeBool(br, 205) == 0) {
        return 0;
    }
    sign = -2 * VP6_DecodeBool128(br) + 1;
    if (VP6_DecodeBool(br, 171) == 0) {
        return (unsigned int)sign << (3 - VP6_DecodeBool(br, 83));
    }
    if (VP6_DecodeBool(br, 199) == 0) {
        if (VP6_DecodeBool(br, 140)) {
            return sign * 12;
        }
        if (VP6_DecodeBool(br, 125)) {
            return sign * 16;
        }
        if (VP6_DecodeBool(br, 104)) {
            return sign * 20;
        }
        return sign * 24;
    }
    return sign * VP6_bitread(br, 7) * 4;
}

// Read the updates to the mode probabilities, then derive the tree each macroblock's mode is read with.
void VP6_DecodeModeProbs(PB_INSTANCE *pbi)
{
    int type, mode;

    for (type = 0; type < 3; ++type) {
        if (VP6_DecodeBool(&pbi->br, 174)) {
            int set = VP6_bitread(&pbi->br, 4);

            for (mode = 0; mode < 10; ++mode) {
                pbi->modeProbability[type][1][mode] = lbl_80608678[type][set][mode][0];
                pbi->modeProbability[type][0][mode] = lbl_80608678[type][set][mode][1];
            }
        }
        if (VP6_DecodeBool(&pbi->br, 254)) {
            for (mode = 0; mode < 10; ++mode) {
                int probability;

                probability = VP6_decodeModeDiff(pbi) + pbi->modeProbability[type][1][mode];
                pbi->modeProbability[type][1][mode] = probability < 0 ? 0 : (probability > 255 ? 255 : probability);
                probability = VP6_decodeModeDiff(pbi) + pbi->modeProbability[type][0][mode];
                pbi->modeProbability[type][0][mode] = probability < 0 ? 0 : (probability > 255 ? 255 : probability);
            }
        }
    }
    VP6_BuildModeTree(pbi);
}
