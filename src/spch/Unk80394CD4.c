/* The queue time adjustment and speech RNG keep their existing object edges. */
#include "spch.h"

/* Set the tick offset used when the event queue checks pending entries. */
void SPCH_SetQueueLookahead(unsigned int ticks) {
    lbl_8069B9B4 = ticks;
}

/* Expand a seed into the six-word speech random state. */
void iSPCH_EACseedrandom(unsigned int seed) {
    lbl_80624438[0] = seed + 0xf22d0e56U;
    lbl_80624438[1] = lbl_80624438[0] + 0x96041893U;
    lbl_80624438[2] = lbl_80624438[1] + 0x3df3b646U;
    lbl_80624438[3] = lbl_80624438[2] + 0x40dde76dU;
    lbl_80624438[4] = lbl_80624438[3] + 0x97327ae1U;
    lbl_80624438[5] = lbl_80624438[4] + 0xd1a9fbe7U;
}
