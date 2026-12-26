// The direction that a stream comes from.
#include "snd/sndstream.h"
#include "realcore/realfile/stream.h"
#include "snd/satospkr.h"

#include <string.h>

// Turns a source channel of a stream to an angle in degrees, or turns the whole sound by that angle.
int SNDSTRM_setazimuth(int sndStrmHandle, Snd::Channel sourceChannel, float azimuth) {
    int i;

    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(sndStrmHandle);
    if (!stream) {
        return SNDERR_INV_PARAM;
    }
    unsigned short angle = Snd::Util::Az360To65536(azimuth);
    stream->useOldAzimuthBehaviour = 0;
    if (sourceChannel == Snd::CHANNEL_ALL) {
        float sourceAzimuth;
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            sourceAzimuth = Snd::AZIMUTH_DEFAULT;
        } else {
            sourceAzimuth = azimuth;
        }
        for (int channel = 0; channel < Snd::CHANNEL_MAX; ++channel) {
            Snd::StreamSourceChannelState *source = &stream->sourceChannelState[channel];
            source->isDirect = 0;
            source->azimuth = sourceAzimuth;
        }
    } else {
        Snd::StreamSourceChannelState *source = &stream->sourceChannelState[sourceChannel];
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            source->azimuth = Snd::AZIMUTH_DEFAULT;
            source->isDirect = 0;
        } else {
            source->azimuth = azimuth;
            source->isDirect = 1;
        }
    }
    int master = SNDVOICEI_get(stream->shandle);
    if (master < 0) {
        return SND_OK;
    }
    CHANPUB *masterVoice = &sndgs.chan[master];
    if (sourceChannel == Snd::CHANNEL_ALL) {
        if (azimuth == Snd::AZIMUTH_DEFAULT) {
            const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][masterVoice->numchan - 1];
            for (i = 0; i < masterVoice->numchan; ++i) {
                int voice = masterVoice->voices[i];
                sndgs.chan[voice].azimuth = azimuths[i] << 8;
                Snd::Hal::SetPan(voice);
            }
        } else {
            const unsigned char *offsets = lbl_806099A0[stream->cursf.channels - 1];
            for (i = 0; i < masterVoice->numchan; ++i) {
                int voice = masterVoice->voices[i];
                sndgs.chan[voice].azimuth = angle + (offsets[i] << 8);
                Snd::Hal::SetPan(voice);
            }
        }
    } else {
        int index = Snd::gChannelToVoiceIndexLut[masterVoice->numchan - 1][sourceChannel];
        int voice = masterVoice->voices[index];
        CHANPUB *channel = &sndgs.chan[voice];
        if (index != Snd::NO_VOICE) {
            if (azimuth == Snd::AZIMUTH_DEFAULT) {
                const unsigned char *azimuths = lbl_80609910[Snd::gFoldDownTarget][masterVoice->numchan - 1];
                channel->azimuth = azimuths[index] << 8;
            } else {
                channel->azimuth = angle;
            }
            Snd::Hal::SetPan(voice);
        }
    }
    return SND_OK;
}
