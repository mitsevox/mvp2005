// Checks how a sound asks to be played.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

// Finds the next way of playing, from the preferred one on, that both the system and the patch allow.
// Returns the ways they have in common, or 0 when none is left.
int SNDI_validrendermode(int *prenderindex, SNDIPATCHHEADER *pph) {
    int common = 0;
    int shared;

    for (; *prenderindex < sndgs.sso.set.numrendermodes; ++*prenderindex) {
        common = sndgs.sso.set.rendermode[*prenderindex] & SND_PLAYLOC_DEVICES;
        int devices = pph->rendermode & SND_PLAYLOC_DEVICES;
        // FAKEMATCH: nothing reads shared until the spaces below set it again; it keeps the test of the devices in cr0.
        shared = common != 0;
        if (devices) {
            common &= pph->rendermode;
            if (!common) {
                // FAKEMATCH: not read either; it keeps this step to the next way of playing apart from the other.
                shared = 0;
                continue;
            }
        }
        shared = sndgs.sso.set.rendermode[*prenderindex] & SND_PLAYLOC_SPACES;
        if (pph->rendermode & SND_PLAYLOC_SPACES) {
            shared &= pph->rendermode;
            common |= shared;
            if (!shared) {
                common = 0;
                continue;
            }
        } else {
            common |= shared;
        }
        if (common) {
            ++*prenderindex;
            return common;
        }
    }
    return common;
}
