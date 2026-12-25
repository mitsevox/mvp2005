#include "snd/satospkr.h"
#include "snd/sndstream.h"

// For one to six channels, the place of each speaker in a stream's faders. -128 is a speaker without one.
signed char gStreamSpeakers[6][6] = {
    {0, -128, -128, -128, -128, -128},
    {1, 2, -128, -128, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 2, 3, 4, -128, -128},
    {-128, -128, -128, -128, -128, -128},
    {1, 0, 2, 3, 4, 5},
};

namespace Snd {

// Detaches active faders before destroying the stream's source channels.
void StreamRemoveFaders(SNDSTREAMCHANNEL *stream) {
    for (int i = 0; i < 6; ++i) {
        StreamSourceChannelState *source = &stream->sourceChannelState[i];
        if (source->fader.incrementPerUpdate != 0.0f) {
            Util::RemoveVariableTimerClient(&source->fader.variableTimerClient);
        }
    }
}

} // namespace Snd

// Starts a stream's voices with the levels, volumes and angles its source channels were given before.
void SNDSTRMI_startstream(SNDSTREAMCHANNEL *stream) {
    unsigned int i;
    int fx;

    stream->shandle = SNDPKTPLAY_start(stream->packetinstancehandle, &stream->cursf, &stream->cursa, &stream->po);
    int master = SNDVOICEI_get(stream->shandle);
    for (i = 0; i < stream->cursf.channels; ++i) {
        int voice = sndgs.chan[master].voices[i];
        CHANPUB *channel = &sndgs.chan[voice];
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[gStreamSpeakers[stream->cursf.channels - 1][i]];
        for (fx = 0; fx < gFxBusCount; ++fx) {
            channel->pFxVolume[fx].fxLevel = stream->pFxVolume[fx].fxLevel;
            SNDfxlevel(stream->shandle, fx, (int)(channel->pFxVolume[fx].fxLevel * 127.0f));
        }
        channel->programmedVol = source->vol;
        Snd::Util::FastVol(channel);
        Snd::Hal::SetVol(voice);
    }
    if (!stream->useOldAzimuthBehaviour) {
        const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][stream->cursf.channels - 1];
        const unsigned char *offsets = lbl_806099A0[stream->cursf.channels - 1];
        for (i = 0; i < stream->cursf.channels; ++i) {
            int voice = sndgs.chan[master].voices[i];
            CHANPUB *channel = &sndgs.chan[voice];
            Snd::StreamSourceChannelState *source = &stream->sourceChannelState[gStreamSpeakers[stream->cursf.channels - 1][i]];
            if (source->azimuth == Snd::AZIMUTH_DEFAULT) {
                channel->azimuth = azimuths[i] << 8;
            } else {
                channel->azimuth = SNDI_ftoiround(source->azimuth * (65536.0f / 360.0f));
                if (!source->isDirect) {
                    channel->azimuth += offsets[i] << 8;
                }
            }
            Snd::Hal::SetPan(voice);
        }
    }
    for (i = 0; i < 1; ++i) {
        if (stream->filter[i].filter) {
            SNDCTRL_filteradd(stream->shandle, &stream->filter[i]);
        }
    }
    stream->state = SNDSTREAM_PLAYING;
}
