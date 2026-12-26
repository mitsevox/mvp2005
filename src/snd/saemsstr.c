// Both SN maps identify the AEMS stream players and input adapters in saemsstr.o.
#include "snd/cmn/saemsi.h"

// The kinds of input that a stream has. A player's bank says which kind each of its inputs is.
enum {
    STREAMINPUT_PITCHMULT = 0,
    STREAMINPUT_TIMEMULT = 1,
    STREAMINPUT_VOL = 2,
    STREAMINPUT_AZIMUTH = 3,
    STREAMINPUT_STUB = 4,
    STREAMINPUT_FXWET0 = 5,
    STREAMINPUT_LOWPASS = 6,
    STREAMINPUT_HIGHPASS = 7,
    STREAMINPUT_DRYLEVEL = 8,
    STREAMINPUT_MAX = 12
};

// A stream channel is new until the stream task has queued its files.
enum {
    STREAMSTATE_NEW = 0,
    STREAMSTATE_QUEUED = 1
};

// A handle is the number of the channel, and above it a count that goes up each time the channel is taken.
enum {
    STREAMHANDLE_CHANNEL = 0x7F,
    STREAMHANDLE_COUNT_ONE = 0x80,
    STREAMHANDLE_LIMIT = 0x3FFFFFFF // Keeps the count from reaching the sign.
};

// What each player's stream gets room for.
enum {
    STREAM_MAX_REQUESTS = 3,
    STREAM_MAX_CHUNKS = 45
};

// Finds the stream channel a handle names, or none when another sound has taken the channel over.
static inline AemsDef::SNDAEMSSTREAMCHANNEL *SNDAEMSI_getstreamchannel(int handle) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = 0;
    AemsDef::SNDAEMSSTREAMCHANNEL *entry = &sndaems.pstreamchannel[handle & STREAMHANDLE_CHANNEL];
    if (handle == entry->handle) {
        stream = entry;
    }
    return stream;
}

// Takes a free stream channel. When there is none, it takes the oldest channel of the lowest priority, if that is
// lower than the priority asked for. Returns the channel's new handle.
int SNDAEMSI_streamgethandle(int priority) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = (AemsDef::SNDAEMSSTREAMCHANNEL *)sndaems.freestreams.Pop();
    if (stream) {
        sndaems.allocatedstreams.Push(&stream->ln);
    } else {
        unsigned int oldest = 0xFFFFFFFF;
        int lowest = priority - 1;
        for (AemsDef::SNDAEMSSTREAMCHANNEL *entry = (AemsDef::SNDAEMSSTREAMCHANNEL *)sndaems.allocatedstreams.GetHead(); entry;
             entry = (AemsDef::SNDAEMSSTREAMCHANNEL *)entry->ln.GetNext()) {
            if (entry->priority < lowest) {
                lowest = entry->priority;
                oldest = entry->timestamp;
                stream = entry;
            } else if (entry->priority == lowest && entry->timestamp < oldest) {
                oldest = entry->timestamp;
                stream = entry;
            }
        }
        if (!stream) {
            return SNDERR_ALLOCATE;
        }
        SNDSTRM_purge(stream->sndstrmhandle);
    }
    stream->handle = (stream->handle & STREAMHANDLE_LIMIT) + STREAMHANDLE_COUNT_ONE;
    stream->timestamp = sndgs.audiotick;
    stream->priority = priority;
    return stream->handle;
}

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

// Starts a stream for a player: gives the channel the player's inputs, and leaves the file to the stream task.
AemsDef::PLAYERHANDLE SNDAEMSI_playerplaystream(AemsDef::PLAYERSTATE *player, AemsDef::SAMPLEENTRY *sample) {
    AemsDef::PLAYERHANDLE handle;
    int i;

    handle.u.streamhandle = SNDAEMSI_streamgethandle(sample->priority);
    if (handle.u.streamhandle >= 0) {
        int values[STREAMINPUT_MAX];
        AemsDef::SNDAEMSSTREAMCHANNEL *stream = SNDAEMSI_getstreamchannel(handle.u.streamhandle);
        stream->psampleentry = sample;
        stream->filename = player->settings.pModuleBank->streamfilepath;
        stream->fileoffset = player->settings.pModuleBank->streamfileoffset;
        stream->state = STREAMSTATE_NEW;
        values[STREAMINPUT_PITCHMULT] = 0x1000;
        values[STREAMINPUT_TIMEMULT] = 0x1000;
        values[STREAMINPUT_VOL] = 0x7FFF;
        values[STREAMINPUT_AZIMUTH] = 0;
        values[STREAMINPUT_STUB] = 0;
        values[STREAMINPUT_FXWET0] = 0;
        values[STREAMINPUT_LOWPASS] = 0xFFFF;
        values[STREAMINPUT_HIGHPASS] = 0;
        values[STREAMINPUT_DRYLEVEL] = 0x7FFF;
        AemsDef::PLAYERINPUTSTATE *input = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(player + 1);
        for (i = 0; i < player->settings.numinputs; ++i, ++input) {
            values[input->settings.type] = input->value;
        }
        for (i = 0; i <= STREAMINPUT_DRYLEVEL; ++i) {
            if (stream->input[i] != values[i]) {
                gStreamInterfaceFns[i](stream->sndstrmhandle, values[i]);
                stream->input[i] = values[i];
            }
        }
        if (player->settings.updateoutputs) {
            AemsDef::PLAYEROUTPUTS *outputs = reinterpret_cast<AemsDef::PLAYEROUTPUTS *>(input);
            outputs->timeleft = 0x7FFFFFFF;
            outputs->timecurr = 0;
        }
    }
    return handle;
}

// Pause the stream only while the complete handle still identifies its channel.
void SNDAEMSI_playerpausestream(AemsDef::PLAYERHANDLE player) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = SNDAEMSI_getstreamchannel(player.u.streamhandle);
    if (stream != 0) {
        SNDSTRM_setvol(stream->sndstrmhandle, Snd::CHANNEL_ALL, 0.0f);
        SNDSTRM_pitchmult(stream->sndstrmhandle, 0);
    }
}

// Restores the pitch and volume inputs of a paused stream whose handle is still active.
void SNDAEMSI_playerunpausestream(AemsDef::PLAYERSTATE *player) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = SNDAEMSI_getstreamchannel(player->settings.handle.u.streamhandle);
    if (stream != 0) {
        AemsDef::PLAYERINPUTSTATE *input = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(player + 1);
        for (int i = 0; i < player->settings.numinputs; ++i, ++input) {
            if (input->settings.type == STREAMINPUT_PITCHMULT || input->settings.type == STREAMINPUT_VOL) {
                stream->input[input->settings.type] = input->value;
            }
        }
        SNDAEMSI_streampitchmult(stream->sndstrmhandle, stream->input[STREAMINPUT_PITCHMULT]);
        SNDAEMSI_streamvol(stream->sndstrmhandle, stream->input[STREAMINPUT_VOL]);
    }
}

// Releases the matching channel to the free list after purging its queued audio.
void SNDAEMSI_playerstopstream(AemsDef::PLAYERSTATE *player) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = SNDAEMSI_getstreamchannel(player->settings.handle.u.streamhandle);
    if (stream != 0) {
        SNDSTRM_purge(stream->sndstrmhandle);
        sndaems.allocatedstreams.Remove(&stream->ln);
        sndaems.freestreams.Push(&stream->ln);
        if (player->settings.prevplaycontrol[0] == 2) {
            SNDAEMSI_playerunpausestream(player);
        }
    }
}

// Passes a playing stream its changed inputs and works out how much of it was heard and is left, in milliseconds.
// Returns 0 when the stream is over.
int SNDAEMSI_playerupdatestream(AemsDef::PLAYERSTATE *player) {
    AemsDef::SNDAEMSSTREAMCHANNEL *stream = SNDAEMSI_getstreamchannel(player->settings.handle.u.streamhandle);
    if (!stream) {
        return SNDAEMSI_playerresetoutputs(player);
    }
    SNDSTREAMCHANNEL *channel = SNDSTRMI_getstreamptr(stream->sndstrmhandle);
    if (stream->state == STREAMSTATE_QUEUED && channel->allocatedrequests.items == 0 && stream->psampleentry->type == SAMPLETYPE_STREAM) {
        sndaems.allocatedstreams.Remove(&stream->ln);
        sndaems.freestreams.Push(&stream->ln);
        return SNDAEMSI_playerresetoutputs(player);
    }
    AemsDef::PLAYERINPUTSTATE *input = reinterpret_cast<AemsDef::PLAYERINPUTSTATE *>(player + 1);
    for (int i = 0; i < player->settings.numinputs; ++i, ++input) {
        if (stream->input[input->settings.type] != input->value) {
            gStreamInterfaceFns[input->settings.type](stream->sndstrmhandle, input->value);
            stream->input[input->settings.type] = input->value;
        }
    }
    AemsDef::PLAYEROUTPUTS *outputs = reinterpret_cast<AemsDef::PLAYEROUTPUTS *>(input);
    if (player->settings.updateoutputs) {
        if (stream->state == STREAMSTATE_QUEUED) {
            Snd::SNDSTREAMREQUEST *request = (Snd::SNDSTREAMREQUEST *)channel->allocatedrequests.phead;
            if (channel->cursf.samplerate != 0) {
                float msPerFrame = 1000.0f / channel->cursf.samplerate;
                if (request) {
                    if (stream->leadinrequesthandle == request->sndrequesthandle) {
                        stream->leadinsamples = request->totalframes;
                        outputs->timecurr = SNDI_ftoiround(request->currentframe * msPerFrame);
                    } else {
                        outputs->timeleft = SNDI_ftoiround((request->totalframes - request->currentframe) * msPerFrame);
                        outputs->timecurr = SNDI_ftoiround((stream->leadinsamples + request->currentframe) * msPerFrame);
                    }
                }
            }
        } else {
            outputs->timeleft = 0x7FFFFFFF;
            outputs->timecurr = 0;
        }
    }
    return 1;
}

// Queues the files of the streams that were just started, and the next pass of those that loop. Then catches up
// with the timer updates that came in while it worked.
void SNDAEMSI_streamsystemtask() {
    sndaems.instreamsynctask = true;
    SNDSYS_entercritical();
    for (AemsDef::SNDAEMSSTREAMCHANNEL *stream = (AemsDef::SNDAEMSSTREAMCHANNEL *)sndaems.allocatedstreams.GetHead(); stream;
         stream = (AemsDef::SNDAEMSSTREAMCHANNEL *)stream->ln.GetNext()) {
        if (stream->state == STREAMSTATE_NEW) {
            stream->leadinrequesthandle = -1;
            stream->leadinsamples = 0;
            if (stream->psampleentry->type == SAMPLETYPE_STREAM) {
                SNDSYS_leavecritical();
                SNDSTRM_queuefile(stream->sndstrmhandle, 0, stream->filename, stream->fileoffset + stream->psampleentry->u.stream.offset);
                SNDSYS_entercritical();
            } else {
                SNDSYS_leavecritical();
                stream->leadinrequesthandle = SNDSTRM_queuefile(
                    stream->sndstrmhandle, 1000, stream->filename, stream->fileoffset + stream->psampleentry->u.loopedstream.leadinoffset
                );
                SNDSYS_entercritical();
            }
            stream->state = STREAMSTATE_QUEUED;
        }
        if (stream->state == STREAMSTATE_QUEUED && stream->psampleentry->type == SAMPLETYPE_LOOPEDSTREAM
            && SNDSTRMI_getstreamptr(stream->sndstrmhandle)->freerequests.items > 0) {
            SNDSYS_leavecritical();
            SNDSTRM_queuefile(stream->sndstrmhandle, 0, stream->filename, stream->fileoffset + stream->psampleentry->u.loopedstream.loopoffset);
            SNDSYS_entercritical();
        }
    }
    sndaems.instreamsynctask = false;
    while (sndaems.timerUpdatesSkipped > 0) {
        SNDAEMSI_timerupdate(sndaems.variabletimerclient.pClientData);
        --sndaems.timerUpdatesSkipped;
    }
    SNDSYS_leavecritical();
}

// Gives the streams of the AEMS players their channels and buffers out of the caller's memory.
// Returns how much of each stream's share is left for its data.
extern "C" int SNDAEMS_streaminit(void *memory, int memorySize, int streams) {
    int i;

    SNDAEMSI_streamrestore();
    sndgs.aemsstreamrestore = SNDAEMSI_streamrestore;
    SNDAEMSplayerplayfn[SAMPLETYPE_LOOPEDSTREAM] = SNDAEMSplayerplayfn[SAMPLETYPE_STREAM] = SNDAEMSI_playerplaystream;
    SNDAEMSplayerstopfn[SAMPLETYPE_LOOPEDSTREAM] = SNDAEMSplayerstopfn[SAMPLETYPE_STREAM] = SNDAEMSI_playerstopstream;
    SNDAEMSplayerpausefn[SAMPLETYPE_LOOPEDSTREAM] = SNDAEMSplayerpausefn[SAMPLETYPE_STREAM] = SNDAEMSI_playerpausestream;
    SNDAEMSplayerunpausefn[SAMPLETYPE_LOOPEDSTREAM] = SNDAEMSplayerunpausefn[SAMPLETYPE_STREAM] = SNDAEMSI_playerunpausestream;
    SNDAEMSplayerupdatefn[SAMPLETYPE_LOOPEDSTREAM] = SNDAEMSplayerupdatefn[SAMPLETYPE_STREAM] = SNDAEMSI_playerupdatestream;

    SNDSYS_entercritical();
    sndaems.pstreamchannel = (AemsDef::SNDAEMSSTREAMCHANNEL *)memory;
    sndaems.streamchannels = streams;
    int channelsSize = streams * sizeof(AemsDef::SNDAEMSSTREAMCHANNEL);
    memory = (char *)memory + channelsSize;
    memorySize -= channelsSize;
    int streamSize = memorySize / streams;
    streamSize &= 0x7FFFFFFC;
    SNDPLAYOPTS options;
    SNDplaysetdef(&options);
    options.fxlevel0 = 0;
    for (i = 0; i < streams; ++i) {
        AemsDef::SNDAEMSSTREAMCHANNEL *stream = &sndaems.pstreamchannel[i];
        sndaems.freestreams.Push(&stream->ln);
        stream->sndstrmhandle = SNDSTRM_create(&options, STREAM_MAX_REQUESTS, STREAM_MAX_CHUNKS, memory, streamSize);
        memory = (char *)memory + streamSize;
        stream->handle = i;
        stream->input[STREAMINPUT_PITCHMULT] = 0x1000;
        stream->input[STREAMINPUT_TIMEMULT] = 0x1000;
        stream->input[STREAMINPUT_VOL] = 0x7FFF;
        stream->input[STREAMINPUT_AZIMUTH] = 0;
        stream->input[STREAMINPUT_STUB] = 0;
        stream->input[STREAMINPUT_FXWET0] = 0;
        stream->input[STREAMINPUT_LOWPASS] = 0xFFFF;
        stream->input[STREAMINPUT_HIGHPASS] = 0;
        stream->input[STREAMINPUT_DRYLEVEL] = 0x7FFF;
    }
    iSNDserveraddclient(SNDAEMSI_streamsystemtask);
    SNDSYS_leavecritical();
    return streamSize - SNDSTRM_overhead(STREAM_MAX_REQUESTS, STREAM_MAX_CHUNKS);
}

// Closes the players' streams and forgets their channels.
int SNDAEMSI_streamrestore() {
    if (!sndaems.pstreamchannel) {
        return 0;
    }
    iSNDserverremoveclient(SNDAEMSI_streamsystemtask);
    for (int i = 0; i < sndaems.streamchannels; ++i) {
        AemsDef::SNDAEMSSTREAMCHANNEL *stream = &sndaems.pstreamchannel[i];
        SNDSTRM_destroy(stream->sndstrmhandle);
    }
    sndaems.freestreams.Reset();
    sndaems.allocatedstreams.Reset();
    sndaems.streamchannels = 0;
    sndaems.pstreamchannel = 0;
    return 0;
}
