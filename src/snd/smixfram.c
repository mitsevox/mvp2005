// How far the mixer has come in a voice's sound.
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"
#include "snd/sndmixer.h"
#include "snd/sndstream.h"

#include <string.h>

// Returns the unpacker's current frame or -1 when the voice does not publish a cursor.
extern "C" int MIX_getframe(int index) {
    SNDMIXVOICE *voice = &lbl_806AA2D4.voices[index];
    if (voice->getFrame) {
        return voice->getFrame(voice->unpack);
    }
    return -1;
}
