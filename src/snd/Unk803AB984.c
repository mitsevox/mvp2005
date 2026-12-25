#include "snd/cmn/sndcmn.h"
#include "snd/sndstream.h"
#include "snd/ssys.h"

// The heap that the game gave to the sound system.
void *gSoundHeap = 0;

// The output mode the sound system starts in.
Snd::OutputMode gOutputMode = Snd::OUTPUTMODE_PROLOGIC2;

// The volume that scales every voice.
float Snd::gMasterVol = 1.0f;

// How many effects a voice can be sent to.
int gFxBusCount = 1;
// The voice counts that wait for the running sound system, by device.
DeferredVoiceCount lbl_8069CB5C[4];
// Four more that Init marks as not waiting. Nothing else uses them.
DeferredVoiceCount lbl_8069CB7C[4];
DeferredOutputMode lbl_8069CB9C;
int lbl_8069CBA4;

// Which voice of a sound plays from each output channel (Snd::Channel), by the sound's number of channels.
const signed char Snd::gChannelToVoiceIndexLut[6][6] = {
    {0, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, 0, 1, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, 0, 1, 2, 3, Snd::NO_VOICE},
    {Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {1, 0, 2, 3, 4, 5},
};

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

// Sets the volume of one source channel of a stream, or of all of them, and ends its fade.
int SNDSTRM_setvol(int sndstreamhandle, Snd::Channel sourceChannel, float vol) {
    int i = 0;

    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndstreamhandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    if (sourceChannel == Snd::CHANNEL_ALL) {
        for (; i < Snd::CHANNEL_MAX; ++i) {
            Snd::StreamVolSetState(&stream->sourceChannelState[i], vol);
        }
    } else {
        Snd::StreamVolSetState(&stream->sourceChannelState[sourceChannel], vol);
    }
    int master = SNDVOICEI_get(stream->shandle);
    if (master < 0) {
        return SND_OK;
    }
    if (sourceChannel == Snd::CHANNEL_ALL) {
        CHANPUB *masterVoice = &sndgs.chan[master];
        int changed = 0;
        for (i = 0; i < masterVoice->numchan; ++i) {
            int voice = masterVoice->voices[i];
            CHANPUB *channel = &sndgs.chan[voice];
            if (channel->programmedVol != vol) {
                changed = 1;
                channel->programmedVol = vol;
                Snd::Util::FastVol(channel);
                Snd::Hal::SetVol(voice);
            }
        }
        if (changed) {
            for (i = 0; i < gFxBusCount; ++i) {
                SNDPLATFORM_setfxlevel(master, i);
            }
        }
    } else {
        CHANPUB *masterVoice = &sndgs.chan[master];
        int index = Snd::gChannelToVoiceIndexLut[masterVoice->numchan - 1][sourceChannel];
        if (index != Snd::NO_VOICE) {
            int voice = masterVoice->voices[index];
            CHANPUB *channel = &sndgs.chan[voice];
            channel->fadePer100Hz = 0.0f;
            if (channel->programmedVol != vol) {
                channel->programmedVol = vol;
                Snd::Util::FastVol(channel);
                Snd::Hal::SetVol(voice);
                for (i = 0; i < gFxBusCount; ++i) {
                    SNDPLATFORM_setfxlevel(master, i);
                }
            }
        }
    }
    return SND_OK;
}

// Reports whether the hardware can play a mode: mono and Pro Logic II always, stereo with two channels or more.
Snd::Result Snd::System::CapOutputMode(OutputMode mode, bool *psupported) {
    SNDSYSOPTS options;

    *psupported = false;
    SNDI_getopts(&options);
    switch (mode) {
    case OUTPUTMODE_STEREO:
        if (options.cap.outputchannelsmax > 1) {
            *psupported = true;
        }
        break;
    case OUTPUTMODE_MONO:
    case OUTPUTMODE_PROLOGIC2:
        *psupported = true;
        break;
    case OUTPUTMODE_4POINT0:
    case OUTPUTMODE_5POINT1:
    case OUTPUTMODE_DTS4POINT0:
    case OUTPUTMODE_DTS5POINT1:
        break;
    }
    return RESULT_OK;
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

// Sets how many voices a device may use. While the sound system runs, the count waits for the next start.
Snd::Result Snd::System::SetVoices(Device device, int voices) {
    SNDSYSOPTS options;

    SNDI_getopts(&options);
    switch (device) {
    case DEVICE_MAIN:
        if (!sndgs.installed) {
            options.set.voicesmaincpu = voices;
        } else {
            lbl_8069CB5C[device].voices = voices;
            lbl_8069CB5C[device].pending = 1;
        }
        break;
    case DEVICE_HARDWARE:
        if (!sndgs.installed) {
            options.set.voicesdsp = voices;
        } else {
            lbl_8069CB5C[device].voices = voices;
            lbl_8069CB5C[device].pending = 1;
        }
        break;
    default:
        return RESULT_ERR_INVOPT;
    }
    if (!sndgs.installed) {
        SNDI_setopts(&options);
    }
    return RESULT_OK;
}

// The GameCube has no compatibility levels.
Snd::Result Snd::System::SetCompatibilityLevel(CompatibilityMode) {
    return RESULT_ERR_INVOPT;
}

// Starts the sound system with the chosen heap and output mode.
Snd::Result Snd::System::Init(const int headerversion) {
    SNDSYSOPTS options;

    Result result = SNDI_getopts(&options);
    if (result < 0) {
        // EA converts the error a second time here, so most errors come back as RESULT_ERR_GENERAL.
        return SNDI_converterror(result);
    }
    for (int i = 0; i < DEVICE_MAX; ++i) {
        lbl_8069CB5C[i].pending = 0;
        lbl_8069CB7C[i].pending = 0;
    }
    lbl_8069CB9C.pending = 0;
    sndgs.logmixing = 0;
    sndgs.logcallbackfn = 0;
    SNDPLATFORM_ModeSetUp(&options, gOutputMode);
    SNDI_setopts(&options);
    SNDSYSI_init(gSoundHeap, lbl_8069CBA4, headerversion);
    return RESULT_OK;
}
