// The volume of a stream.
#include "snd/cmn/sndcmn.h"
#include "snd/sndstream.h"
#include "snd/ssys.h"

// Which voice of a sound plays from each output channel (Snd::Channel), by the sound's number of channels.
const signed char Snd::gChannelToVoiceIndexLut[6][6] = {
    {0, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, 0, 1, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {Snd::NO_VOICE, 0, 1, 2, 3, Snd::NO_VOICE},
    {Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE, Snd::NO_VOICE},
    {1, 0, 2, 3, 4, 5},
};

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
