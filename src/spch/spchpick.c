/* FIFA and UEFA place the sentence-choice handlers in spchpick.o. */
#include "spch.h"

/* A channel can play its saved choice once a sentence is ready. */
int iSPCH_HasChosenSentence(unsigned int channel) {
    return lbl_8069B9C0[channel].valid;
}

/* Check whether the required parameter has been set for this mode. */
int iSPCH_TestValidParm(unsigned int modes, unsigned int value, int parameter) {
    int valid = 0;
    switch ((modes >> (2 * parameter)) & 3) {
    case 1:
        if (value != 0)
            valid = 1;
        break;
    case 2:
        if (value != (unsigned int)-1)
            valid = 1;
        break;
    }
    return valid;
}

/* The database stores the chance of this sentence being considered as a percentage. */
int iSPCH_CheckFrequency(VoxSentence *sentence) {
    return iSPCH_Rand(100, -1) < sentence->frequency;
}
