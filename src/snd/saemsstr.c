// Both SN maps identify the AEMS stream players and input adapters in saemsstr.o.
#include "snd/cmn/saemsi.h"

// Keeps the AEMS pitch multiplier in its unsigned fixed-point range.
void SNDAEMSI_streampitchmult(int handle, int value) {
    SNDSTRM_pitchmult(handle, SNDI_clipint32(value, 0, 0xFFFF));
}

// Keeps the AEMS time multiplier within the stream player's supported range.
void SNDAEMSI_streamtimemult(int handle, int value) {
    if (value > 0x2000) {
        value = 0x2000;
    } else if (value < 0x800) {
        value = 0x800;
    }
    SNDSTRM_timemult(handle, value);
}

// Converts AEMS volume to a unit scalar for all source channels.
void SNDAEMSI_streamvol(int handle, int value) {
    value = SNDI_clipint32(value, 0, 0x7FFF);
    SNDSTRM_setvol(handle, Snd::CHANNEL_ALL, value * (1.0f / 32767.0f));
}

// Converts the wrapped AEMS angle to degrees for all channels in the stream.
void SNDAEMSI_streamazimuth(int handle, int value) {
    SNDSTRMI_getstreamptr(handle);
    SNDSTRM_setazimuth(handle, Snd::CHANNEL_ALL, (value & 0xFFFF) * (360.0f / 65535.0f));
}

// Converts the AEMS effects send level to the first bus's 7-bit range.
void SNDAEMSI_streamfxwet0(int handle, int value) {
    SNDSTRM_fxlevel(handle, 0, SNDI_clipint32(value, 0, 0x7FFF) >> 8);
}

// Keeps the low-pass cutoff in the unsigned 16-bit range accepted by the stream.
void SNDAEMSI_streamlowpass(int handle, int value) {
    SNDSTRM_lowpass(handle, SNDI_clipint32(value, 0, 0xFFFF));
}

// Limits the high-pass cutoff to the unsigned range accepted by the stream.
void SNDAEMSI_streamhighpass(int handle, int value) {
    SNDSTRM_highpass(handle, SNDI_clipint32(value, 0, 0xFFFF));
}

// Converts the AEMS dry signal level to the stream player's 7-bit range.
void SNDAEMSI_streamdrylevel(int handle, int value) {
    SNDSTRM_drylevel(handle, SNDI_clipint32(value, 0, 0x7FFF) >> 8);
}

// Unused stream inputs share an adapter that leaves playback unchanged.
void SNDAEMSI_streaminputstub(int, int) {}

// What each kind of input of a stream player changes.
AemsDef::PLAYERINTERFACEFN *gStreamInterfaceFns[12] = {
    SNDAEMSI_streampitchmult,
    SNDAEMSI_streamtimemult,
    SNDAEMSI_streamvol,
    SNDAEMSI_streamazimuth,
    SNDAEMSI_streaminputstub,
    SNDAEMSI_streamfxwet0,
    SNDAEMSI_streamlowpass,
    SNDAEMSI_streamhighpass,
    SNDAEMSI_streamdrylevel,
    SNDAEMSI_streaminputstub,
    SNDAEMSI_streaminputstub,
    SNDAEMSI_streaminputstub,
};

// Pause the stream only while the complete handle still identifies its channel.
void SNDAEMSI_playerpausestream(AemsDef::PLAYERHANDLE player) {
    int handle = player.u.streamhandle;
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = 0;
    AemsDef::SNDAEMSSTREAMCHANNEL *entry = &sndaems.pstreamchannel[handle & 0x7F];
    if (handle == entry->handle) {
        stream = entry;
    }
    if (stream != 0) {
        SNDSTRM_setvol(stream->sndstrmhandle, Snd::CHANNEL_ALL, 0.0f);
        SNDSTRM_pitchmult(stream->sndstrmhandle, 0);
    }
}

// Restores the pitch and volume inputs of a paused stream whose handle is still active.
void SNDAEMSI_playerunpausestream(AemsDef::PLAYERSTATE *player) {
    int handle = player->settings.handle.u.streamhandle;
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = 0;
    AemsDef::SNDAEMSSTREAMCHANNEL *entry = &sndaems.pstreamchannel[handle & 0x7F];
    if (handle == entry->handle) {
        stream = entry;
    }
    if (stream != 0) {
        AemsDef::PLAYERINPUTSTATE *input = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(player + 1);
        for (int i = 0; i < player->settings.numinputs; ++i, ++input) {
            if (input->settings.type == 0 || input->settings.type == 2) {
                stream->input[input->settings.type] = input->value;
            }
        }
        SNDAEMSI_streampitchmult(stream->sndstrmhandle, stream->input[0]);
        SNDAEMSI_streamvol(stream->sndstrmhandle, stream->input[2]);
    }
}

// Releases the matching channel to the free list after purging its queued audio.
void SNDAEMSI_playerstopstream(AemsDef::PLAYERSTATE *player) {
    int handle = player->settings.handle.u.streamhandle;
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = 0;
    AemsDef::SNDAEMSSTREAMCHANNEL *entry = &sndaems.pstreamchannel[handle & 0x7F];
    if (handle == entry->handle) {
        stream = entry;
    }
    if (stream != 0) {
        SNDSTRM_purge(stream->sndstrmhandle);
        sndaems.allocatedstreams.Remove(&stream->ln);
        sndaems.freestreams.Push(&stream->ln);
        if (player->settings.prevplaycontrol[0] == 2) {
            SNDAEMSI_playerunpausestream(player);
        }
    }
}
