#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

// Grows a work buffer geometrically and carries its existing elements forward.
void Snd::Util::ReallocBuf(void **buffer, int *curSize, int newMinSize, int sizeofDataType) {
    int oldSize = *curSize;
    if (oldSize < newMinSize) {
        if (oldSize == 0) {
            *curSize = newMinSize;
        } else {
            int newSize = oldSize;
            while (newSize < newMinSize) {
                newSize *= 2;
            }
            *curSize = newSize;
        }
        void *oldBuffer = *buffer;
        void *newBuffer = SNDMEMI_allocz(*curSize * sizeofDataType);
        if (oldBuffer) {
            MemCpy(newBuffer, oldBuffer, oldSize * sizeofDataType);
            SNDMEMI_free(oldBuffer);
        }
        *buffer = newBuffer;
    }
}

// Finds the next way of playing, from the preferred one on, that both the system and the patch allow.
// Returns the ways they have in common, or 0 when none is left.
int SNDI_validrendermode(int *prenderindex, SNDIPATCHHEADER *pph) {
    int common = 0;

    for (; *prenderindex < sndgs.sso.set.numrendermodes; ++*prenderindex) {
        common = sndgs.sso.set.rendermode[*prenderindex] & SND_PLAYLOC_DEVICES;
        if (pph->rendermode & SND_PLAYLOC_DEVICES) {
            common &= pph->rendermode;
            if (!common) {
                continue;
            }
        }
        if (pph->rendermode & SND_PLAYLOC_SPACES) {
            int space = pph->rendermode & (sndgs.sso.set.rendermode[*prenderindex] & SND_PLAYLOC_SPACES);
            common |= space;
            if (!space) {
                common = 0;
                continue;
            }
        } else {
            common |= sndgs.sso.set.rendermode[*prenderindex] & SND_PLAYLOC_SPACES;
        }
        if (common) {
            ++*prenderindex;
            return common;
        }
    }
    return common;
}
