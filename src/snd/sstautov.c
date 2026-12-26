// Volume changes of a stream over time.
#include "snd/sndstream.h"
#include "realcore/realfile/stream.h"
#include "snd/satospkr.h"

#include <string.h>

// Moves a fading source channel one step nearer to its target volume, and stops when it is there.
void Snd::StreamFader(void *pClientData) {
    StreamSourceChannelState *source = (StreamSourceChannelState *)pClientData;

    source->vol += source->fader.incrementPerUpdate;
    if (source->fader.incrementPerUpdate < 0.0f) {
        if (source->vol <= source->fader.targetVol) {
            source->vol = source->fader.targetVol;
            source->fader.incrementPerUpdate = 0.0f;
        }
    } else if (source->vol >= source->fader.targetVol) {
        source->vol = source->fader.targetVol;
        source->fader.incrementPerUpdate = 0.0f;
    }
    SNDSTREAMCHANNEL *stream = (SNDSTREAMCHANNEL *)((char *)source - (offsetof(SNDSTREAMCHANNEL, sourceChannelState) + source->sourceChannel * sizeof(StreamSourceChannelState)));
    int master = SNDVOICEI_get(stream->shandle);
    if (master >= 0) {
        CHANPUB *masterVoice = &sndgs.chan[master];
        int index = gChannelToVoiceIndexLut[masterVoice->numchan - 1][source->sourceChannel];
        if (index != NO_VOICE) {
            int voice = masterVoice->voices[index];
            CHANPUB *channel = &sndgs.chan[voice];
            channel->programmedVol = source->vol;
            Util::FastVol(channel);
            Hal::SetVol(voice);
            for (int fx = 0; fx < gFxBusCount; ++fx) {
                SNDPLATFORM_setfxlevel(master, fx);
            }
        }
    }
    if (source->fader.incrementPerUpdate == 0.0f) {
        Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
    }
}

// Fades source channels to the requested level, or applies it immediately for a nonpositive duration.
int SNDSTRM_autovol(int sndStrmHandle, int time, int targetVol) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndStrmHandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    float volume = targetVol * (1.0f / 127.0f);
    if (time <= 0) {
        return SNDSTRM_setvol(sndStrmHandle, Snd::CHANNEL_ALL, volume);
    }
    for (int channel = 0; channel < Snd::CHANNEL_MAX; ++channel) {
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[channel];
        if (source->fader.incrementPerUpdate != 0.0f) {
            Snd::Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
        }
        source->fader.targetVol = volume;
        source->fader.incrementPerUpdate = (volume - source->vol) * Snd::gVariableTimerPeriod / time;
        if (source->fader.incrementPerUpdate != 0.0f) {
            source->fader.variableTimerClient.pClientFunc = Snd::StreamFader;
            source->fader.variableTimerClient.pClientData = source;
            Snd::Util::AddVariableTimerClient(&source->fader.variableTimerClient);
        }
    }
    return SND_OK;
}
