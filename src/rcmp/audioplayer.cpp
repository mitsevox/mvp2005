// Both SN maps place these sound controls in the audioplayer object.
// The ownership of the following function remains provisional.
#include "audioplayer.h"

#include "realcore/realsystem/realsystem.h"
#include "snd/sndo.h"

namespace RCMP {

// Tap the movie's file stream and queue the audio request under its initial hold.
AUDIO_PLAYER::AUDIO_PLAYER(int stream, int request)
{
    if (!Snd::System::IsInited()) {
        DEBUG_break();
        return;
    }

    mBuffer = 0;
    mRequestHandle = -1;
    mStreamHandle = -1;
    SNDPLAYOPTS options;
    SNDplaysetdef(&options);
    int bufferSize = SNDSTRM_overheadtap(1, 30);
    mBuffer = rcmp_sys.mAlloc("AV::audiobuff", bufferSize, 0, 0, rcmp_sys.mAllocContext);
    mStreamHandle = SNDSTRM_createtap(stream, &options, 1, 30, mBuffer, bufferSize);
    mRequestHandle = SNDSTRM_queuerequestid(mStreamHandle, -1, request);
    mUnk00 = 1.0f;
}

// Stop the tap before returning its backing buffer to the movie host.
AUDIO_PLAYER::~AUDIO_PLAYER()
{
    if (mBuffer) {
        SNDSTRM_destroy(mStreamHandle);
        rcmp_sys.mFree(mBuffer);
        mBuffer = 0;
    }
}

// Change the stream pitch under the sound system's lock.
int AUDIO_PLAYER::SetSpeed(unsigned int speed)
{
    if (mStreamHandle != -1) {
        SNDSYS_entercritical();
        int result = SNDSTRM_pitchmult(mStreamHandle, speed);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}

// Release the start hold once the stream has a valid playback request.
int AUDIO_PLAYER::StartSound()
{
    if (mRequestHandle != -1) {
        SNDSYS_entercritical();
        int result = SNDSTRM_modifyhold(mRequestHandle, SND_CANCEL_HOLD);
        SNDSYS_leavecritical();
        return result;
    }
    return 0;
}

}
