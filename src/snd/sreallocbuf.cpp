// Makes a buffer larger and keeps what is in it.
#include "snd/cmn/sndcmn.h"

// Grows a work buffer geometrically and carries its existing elements forward.
void Snd::Util::ReallocBuf(void **buffer, int *curSize, int newMinSize, int sizeofDataType) {
    int oldSize = *curSize;
    if (oldSize < newMinSize) {
        if (oldSize == 0) {
            *curSize = newMinSize;
        } else {
            while (*curSize < newMinSize) {
                *curSize *= 2;
            }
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
