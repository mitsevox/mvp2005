// Makes a buffer larger and keeps what is in it.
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
