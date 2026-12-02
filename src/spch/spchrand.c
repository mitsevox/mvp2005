/* FIFA and UEFA place the speech random selector in spchrand.o. */
#include "spch.h"

extern void fn_80394DE8(unsigned int seed);
extern int fn_80394E3C(unsigned short value, int historyLength, unsigned short group);
extern unsigned int fn_80394CE0(void);

/* Keep the latest pick in the circular anti-repeat history. */
void iSPCH_AddRandToQueue(unsigned short value, unsigned short group) {
    if (++lbl_80624450 >= 32) {
        lbl_80624450 = 0;
    }
    lbl_8069BEC0[lbl_80624450].value = value;
    lbl_8069BEC0[lbl_80624450].group = group;
}

/* Clear the previous picks and advance the random sequence for this seed. */
void iSPCH_InitRandom(unsigned int seed) {
    int i;
    int discard;
    for (i = 0; i < 32; i++) {
        lbl_8069BEC0[i].group = (unsigned short)-1;
        lbl_8069BEC0[i].value = (unsigned short)-1;
    }
    lbl_80624450 = 0;
    seed += seed << 16;
    fn_80394DE8(seed);
    discard = 32 - (int)seed % 32;
    for (i = 0; i < discard; i++) {
        iSPCH_Rand(10, -1);
    }
}

/* Keep the best candidate in the group's history and return the last draw. */
int iSPCH_Rand(int range, int group) {
    int attempts = 0;
    int done = 0;
    int historyLength = range / 2;
    int bestAge = -1;
    unsigned short value, remembered;

    if (historyLength > 10)
        historyLength = 10;
    value = ((fn_80394CE0() >> 16) * range) >> 16;
    remembered = value;
    if (group != -1) {
        unsigned short historyGroup = group;
        do {
            int age = fn_80394E3C(value, historyLength, historyGroup);
            if (age == -1) {
                remembered = value;
                done = 1;
            } else if (age > bestAge) {
                bestAge = age;
                remembered = value;
            }
            if (++attempts >= 32)
                done = 1;
            if (!done)
                value = ((fn_80394CE0() >> 16) * range) >> 16;
        } while (!done);
        iSPCH_AddRandToQueue(remembered, historyGroup);
    }
    return value;
}
