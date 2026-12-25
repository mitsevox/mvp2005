#include "snd/cmn/sndcmn.h"
#include "snd/ssys.h"

// The heap that the game gave to the sound system.
void *gSoundHeap = 0;

// The output mode the sound system starts in.
Snd::OutputMode gOutputMode = (Snd::OutputMode)8;

// The volume that scales every voice.
float Snd::gMasterVol = 1.0f;

// How many effects a voice can be sent to.
int gFxBusCount = 1;

// Constrains the stream's playback time multiplier to one-half through twice normal speed.
int SNDSTRM_timemult(int sndstreamhandle, int timemult) {
    if (timemult > 0x2000) {
        timemult = 0x2000;
    } else if (timemult < 0x800) {
        timemult = 0x800;
    }
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return -8;
    }
    stream->po.timemult = timemult;
    SNDCTRL_timemult(stream->shandle, timemult);
    return 0;
}

// Saves the selected mode immediately or queues it for the active sound system.
Snd::Result Snd::System::SetOutputMode(OutputMode mode) {
    bool supported;
    CapOutputMode(mode, &supported);
    if (!supported) {
        return RESULT_ERR_INVOPT;
    }
    if (!sndgs.installed) {
        gOutputMode = mode;
    } else {
        lbl_8069CB9C.mode = mode;
        lbl_8069CB9C.pending = 1;
    }
    return RESULT_OK;
}
