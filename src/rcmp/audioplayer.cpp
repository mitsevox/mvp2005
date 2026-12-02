// Both SN maps place these sound controls in the audioplayer object.
// The ownership of the following function remains provisional.
#include "audioplayer.h"

#include "snd/sndo.h"

namespace RCMP {

// Change the stream pitch under the sound system's lock.
int AUDIO_PLAYER::SetSpeed(unsigned int speed)
{
    int result;
    if (mStreamHandle == -1) {
        result = 0;
    } else {
        SNDSYS_entercritical();
        result = SNDSTRM_pitchmult(mStreamHandle, speed);
        SNDSYS_leavecritical();
    }
    return result;
}

// Release the start hold once the stream has a valid playback request.
int AUDIO_PLAYER::StartSound()
{
    int result;
    if (mRequestHandle == -1) {
        result = 0;
    } else {
        SNDSYS_entercritical();
        result = SNDSTRM_modifyhold(mRequestHandle, SND_CANCEL_HOLD);
        SNDSYS_leavecritical();
    }
    return result;
}

}
