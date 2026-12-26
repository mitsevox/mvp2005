#include "criticalpath.h"
#include "decodemode.h"
#include "dframer.h"

// Sixteen sets of odds for the coding modes, for each of the three contexts. The stream picks a set.
const unsigned char VP6_ModeVq[3][16][10][2] = {
    {
        {
            {9,  15},
            {32,  25},
            {7,  19},
            {9,  21},
            {1,  12},
            {14,  12},
            {3,  18},
            {14,  23},
            {3,  10},
            {0,   4}
        },
        {
            {48,  39},
            {1,   2},
            {11,  27},
            {29,  44},
            {7,  27},
            {1,   4},
            {0,   3},
            {1,   6},
            {1,   2},
            {0,   0}
        },
        {
            {21,  32},
            {1,   2},
            {4,  10},
            {32,  43},
            {6,  23},
            {2,   3},
            {1,  19},
            {1,   6},
            {12,  21},
            {0,   7}
        },
        {
            {69,  83},
            {0,   0},
            {0,   2},
            {10,  29},
            {3,  12},
            {0,   1},
            {0,   3},
            {0,   3},
            {2,   2},
            {0,   0}
        },
        {
            {11,  20},
            {1,   4},
            {18,  36},
            {43,  48},
            {13,  35},
            {0,   2},
            {0,   5},
            {3,  12},
            {1,   2},
            {0,   0}
        },
        {
            {70,  44},
            {0,   1},
            {2,  10},
            {37,  46},
            {8,  26},
            {0,   2},
            {0,   2},
            {0,   2},
            {0,   1},
            {0,   0}
        },
        {
            {8,  15},
            {0,   1},
            {8,  21},
            {74,  53},
            {22,  42},
            {0,   1},
            {0,   2},
            {0,   3},
            {1,   2},
            {0,   0}
        },
        {
            {141,  42},
            {0,   0},
            {1,   4},
            {11,  24},
            {1,  11},
            {0,   1},
            {0,   1},
            {0,   2},
            {0,   0},
            {0,   0}
        },
        {
            {8,  19},
            {4,  10},
            {24,  45},
            {21,  37},
            {9,  29},
            {0,   3},
            {1,   7},
            {11,  25},
            {0,   2},
            {0,   1}
        },
        {
            {46,  42},
            {0,   1},
            {2,  10},
            {54,  51},
            {10,  30},
            {0,   2},
            {0,   2},
            {0,   1},
            {0,   1},
            {0,   0}
        },
        {
            {28,  32},
            {0,   0},
            {3,  10},
            {75,  51},
            {14,  33},
            {0,   1},
            {0,   2},
            {0,   1},
            {1,   2},
            {0,   0}
        },
        {
            {100,  46},
            {0,   1},
            {3,   9},
            {21,  37},
            {5,  20},
            {0,   1},
            {0,   2},
            {1,   2},
            {0,   1},
            {0,   0}
        },
        {
            {27,  29},
            {0,   1},
            {9,  25},
            {53,  51},
            {12,  34},
            {0,   1},
            {0,   3},
            {1,   5},
            {0,   2},
            {0,   0}
        },
        {
            {80,  38},
            {0,   0},
            {1,   4},
            {69,  33},
            {5,  16},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   1},
            {0,   0}
        },
        {
            {16,  20},
            {0,   0},
            {2,   8},
            {104,  49},
            {15,  33},
            {0,   1},
            {0,   1},
            {0,   1},
            {1,   1},
            {0,   0}
        },
        {
            {194,  16},
            {0,   0},
            {1,   1},
            {1,   9},
            {1,   3},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   0}
        }
    },
    {
        {
            {41,  22},
            {1,   0},
            {1,  31},
            {0,   0},
            {0,   0},
            {0,   1},
            {1,   7},
            {0,   1},
            {98,  25},
            {4,  10}
        },
        {
            {123,  37},
            {6,   4},
            {1,  27},
            {0,   0},
            {0,   0},
            {5,   8},
            {1,   7},
            {0,   1},
            {12,  10},
            {0,   2}
        },
        {
            {26,  14},
            {14,  12},
            {0,  24},
            {0,   0},
            {0,   0},
            {55,  17},
            {1,   9},
            {0,  36},
            {5,   7},
            {1,   3}
        },
        {
            {209,   5},
            {0,   0},
            {0,  27},
            {0,   0},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   0}
        },
        {
            {2,   5},
            {4,   5},
            {0, 121},
            {0,   0},
            {0,   0},
            {0,   3},
            {2,   4},
            {1,   4},
            {2,   2},
            {0,   1}
        },
        {
            {175,   5},
            {0,   1},
            {0,  48},
            {0,   0},
            {0,   0},
            {0,   2},
            {0,   1},
            {0,   2},
            {0,   1},
            {0,   0}
        },
        {
            {83,   5},
            {2,   3},
            {0, 102},
            {0,   0},
            {0,   0},
            {1,   3},
            {0,   2},
            {0,   1},
            {0,   0},
            {0,   0}
        },
        {
            {233,   6},
            {0,   0},
            {0,   8},
            {0,   0},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   1},
            {0,   0}
        },
        {
            {34,  16},
            {112,  21},
            {1,  28},
            {0,   0},
            {0,   0},
            {6,   8},
            {1,   7},
            {0,   3},
            {2,   5},
            {0,   2}
        },
        {
            {159,  35},
            {2,   2},
            {0,  25},
            {0,   0},
            {0,   0},
            {3,   6},
            {0,   5},
            {0,   1},
            {4,   4},
            {0,   1}
        },
        {
            {75,  39},
            {5,   7},
            {2,  48},
            {0,   0},
            {0,   0},
            {3,  11},
            {2,  16},
            {1,   4},
            {7,  10},
            {0,   2}
        },
        {
            {212,  21},
            {0,   1},
            {0,   9},
            {0,   0},
            {0,   0},
            {1,   2},
            {0,   2},
            {0,   0},
            {2,   2},
            {0,   0}
        },
        {
            {4,   2},
            {0,   0},
            {0, 172},
            {0,   0},
            {0,   0},
            {0,   1},
            {0,   2},
            {0,   0},
            {2,   0},
            {0,   0}
        },
        {
            {187,  22},
            {1,   1},
            {0,  17},
            {0,   0},
            {0,   0},
            {3,   6},
            {0,   4},
            {0,   1},
            {4,   4},
            {0,   1}
        },
        {
            {133,   6},
            {1,   2},
            {1,  70},
            {0,   0},
            {0,   0},
            {0,   2},
            {0,   4},
            {0,   3},
            {1,   1},
            {0,   0}
        },
        {
            {251,   1},
            {0,   0},
            {0,   2},
            {0,   0},
            {0,   0},
            {0,   0},
            {0,   0},
            {0,   0},
            {0,   0},
            {0,   0}
        }
    },
    {
        {
            {2,   3},
            {2,   3},
            {0,   2},
            {0,   2},
            {0,   0},
            {11,   4},
            {1,   4},
            {0,   2},
            {3,   2},
            {0,   4}
        },
        {
            {49,  46},
            {3,   4},
            {7,  31},
            {42,  41},
            {0,   0},
            {2,   6},
            {1,   7},
            {1,   4},
            {2,   4},
            {0,   1}
        },
        {
            {26,  25},
            {1,   1},
            {2,  10},
            {67,  39},
            {0,   0},
            {1,   1},
            {0,  14},
            {0,   2},
            {31,  26},
            {1,   6}
        },
        {
            {103,  46},
            {1,   2},
            {2,  10},
            {33,  42},
            {0,   0},
            {1,   4},
            {0,   3},
            {0,   1},
            {1,   3},
            {0,   0}
        },
        {
            {14,  31},
            {9,  13},
            {14,  54},
            {22,  29},
            {0,   0},
            {2,   6},
            {4,  18},
            {6,  13},
            {1,   5},
            {0,   1}
        },
        {
            {85,  39},
            {0,   0},
            {1,   9},
            {69,  40},
            {0,   0},
            {0,   1},
            {0,   3},
            {0,   1},
            {2,   3},
            {0,   0}
        },
        {
            {31,  28},
            {0,   0},
            {3,  14},
            {130,  34},
            {0,   0},
            {0,   1},
            {0,   3},
            {0,   1},
            {3,   3},
            {0,   1}
        },
        {
            {171,  25},
            {0,   0},
            {1,   5},
            {25,  21},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   0},
            {0,   0}
        },
        {
            {17,  21},
            {68,  29},
            {6,  15},
            {13,  22},
            {0,   0},
            {6,  12},
            {3,  14},
            {4,  10},
            {1,   7},
            {0,   3}
        },
        {
            {51,  39},
            {0,   1},
            {2,  12},
            {91,  44},
            {0,   0},
            {0,   2},
            {0,   3},
            {0,   1},
            {2,   3},
            {0,   1}
        },
        {
            {81,  25},
            {0,   0},
            {2,   9},
            {106,  26},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   1},
            {1,   1},
            {0,   0}
        },
        {
            {140,  37},
            {0,   1},
            {1,   8},
            {24,  33},
            {0,   0},
            {1,   2},
            {0,   2},
            {0,   1},
            {1,   2},
            {0,   0}
        },
        {
            {14,  23},
            {1,   3},
            {11,  53},
            {90,  31},
            {0,   0},
            {0,   3},
            {1,   5},
            {2,   6},
            {1,   2},
            {0,   0}
        },
        {
            {123,  29},
            {0,   0},
            {1,   7},
            {57,  30},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   1},
            {0,   1},
            {0,   0}
        },
        {
            {13,  14},
            {0,   0},
            {4,  20},
            {175,  20},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   1},
            {1,   1},
            {0,   0}
        },
        {
            {202,  23},
            {0,   0},
            {1,   3},
            {2,   9},
            {0,   0},
            {0,   1},
            {0,   1},
            {0,   1},
            {0,   0},
            {0,   0}
        }
    }
};

const unsigned char VP6_BaselineXmittedProbs[4][2][10] = {
    {
        {42,   2,   7,  42,  22,   3,   2,   5,   1,   0},
        {69,   1,   1,  44,   6,   1,   0,   1,   0,   0}
    },
    {
        {8,   1,   8,   0,   0,   2,   1,   0,   1,   0},
        {229,   1,   0,   0,   0,   1,   0,   0,   1,   0}
    },
    {
        {35,   1,   6,  34,   0,   2,   1,   1,   1,   0},
        {122,   1,   1,  46,   0,   1,   0,   0,   1,   0}
    },
    {
        {64,   0,  64,  64,  64,   0,   0,   0,   0,   0},
        {64,   0,  64,  64,  64,   0,   0,   0,   0,   0}
    }
};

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
                pbi->modeProbability[type][1][mode] = VP6_ModeVq[type][set][mode][0];
                pbi->modeProbability[type][0][mode] = VP6_ModeVq[type][set][mode][1];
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
