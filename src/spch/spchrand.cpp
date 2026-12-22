// Draws random numbers that avoid the ones drawn lately, so that lines do not repeat too soon.
#include "spch.h"

// Remembers a pick in the ring of the latest 32.
void iSPCH_AddRandToQueue(unsigned short value, unsigned short group) {
    if (++gSpchRandomHistoryHead >= 32) {
        gSpchRandomHistoryHead = 0;
    }
    gSpchRandomHistory[gSpchRandomHistoryHead].value = value;
    gSpchRandomHistory[gSpchRandomHistoryHead].group = group;
}

// Forgets the previous picks, seeds the generator and throws away its first few numbers.
void iSPCH_InitRandom(unsigned int seed) {
    int i;
    int discard;
    for (i = 0; i < 32; i++) {
        gSpchRandomHistory[i].value = 0xFFFF;
        gSpchRandomHistory[i].group = 0xFFFF;
    }
    gSpchRandomHistoryHead = 0;
    seed += seed << 16;
    iSPCH_EACseedrandom(seed);
    discard = 32 - (int)seed % 32;
    for (i = 0; i < discard; i++) {
        iSPCH_Rand(10, -1);
    }
}

// Draws a number below range. A group other than -1 draws again while the number is among its latest
// picks. When every try was, the least recent one is remembered as the pick, though the last is returned.
int iSPCH_Rand(int range, int group) {
    int attempts = 0;
    int done = 0;
    int historyLength = range / 2;
    int bestAge = -1;
    unsigned short value;
    unsigned short remembered;

    if (historyLength > 10) {
        historyLength = 10;
    }
    value = ((iSPCH_EACrandom() >> 16) * range) >> 16;
    remembered = value;
    if (group != -1) {
        unsigned short historyGroup = group;
        do {
            int age = iSPCH_FindRandInQueue(value, historyLength, historyGroup);
            if (age == -1) {
                remembered = value;
                done = 1;
            } else if (age > bestAge) {
                bestAge = age;
                remembered = value;
            }
            if (++attempts >= 32) {
                done = 1;
            }
            if (!done) {
                value = ((iSPCH_EACrandom() >> 16) * range) >> 16;
            }
        } while (!done);
        iSPCH_AddRandToQueue(remembered, historyGroup);
    }
    return value;
}
