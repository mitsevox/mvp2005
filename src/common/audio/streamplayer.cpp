// The four channels of streamed sound: which of them each part of the game opens, and the memory they share.
// The file's name is ours.
#include "common/audio/audio.h"
#include "common/audio/audiotables.h"
#include "common/audio/soundstream.h"

StreamPlayer* gStreamPlayer = 0;

// No channel has memory until Start.
StreamPlayer::StreamPlayer()
{
    mEnabled = false;
    mFading = false;
    mFadeUpdates = 0;
    mState = AUDIO_STATE_NONE;
    mpBuffer = 0;
    for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
        mChannels[i].mpStream = 0;
        mChannels[i].mpMemory = 0;
        mChannels[i].mSize = 0;
        mChannels[i].mHasFiles = false;
        mChannels[i].mHasCrowd = false;
    }
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mModeStates[i] = AUDIO_STATE_NONE;
    }
}

// The stream player is made the first time something asks for it.
StreamPlayer* StreamPlayer::Get()
{
    if (!gStreamPlayer) {
        gStreamPlayer = new ((cMemHeap*)0) StreamPlayer;
    }
    return gStreamPlayer;
}

// Destroy has freed everything.
StreamPlayer::~StreamPlayer()
{
}

// Makes the channels that any mode uses, in one block of memory. A channel is as large as the first mode that
// plays files on it needs, or the first that has the crowd on it if none does. The rest is as in a full game.
void StreamPlayer::Start()
{
    if (mEnabled == true) {
        int total = 0;
        int i;
        int mode;
        for (i = 0; i < NUM_STREAM_CHANNELS; i++) {
            bool used = false;
            for (mode = 0; mode < NUM_AUDIO_MODES; mode++) {
                if (gAudioModeInfo[mode].mStreamChannels[i] == true) {
                    used = true;
                    break;
                }
            }
            if (used == true) {
                for (mode = 0; mode < NUM_AUDIO_MODES; mode++) {
                    if (!mChannels[i].mHasFiles && gStreamChannelInfo[mode][i].mType == STREAM_TYPE_FILE) {
                        mChannels[i].mHasFiles = true;
                        mChannels[i].mSize = GetBufferSize(i, mode);
                    } else if (!mChannels[i].mHasCrowd && gStreamChannelInfo[mode][i].mType == STREAM_TYPE_CROWD) {
                        mChannels[i].mHasCrowd = true;
                        if (!mChannels[i].mHasFiles) {
                            mChannels[i].mSize = gStreamChannelInfo[mode][i].mSize;
                        }
                    }
                }
            }
            total += mChannels[i].mSize;
        }
        mpBuffer = new ((cMemHeap*)0x400) char[total];
        char* memory = mpBuffer;
        for (i = 0; i < NUM_STREAM_CHANNELS; i++) {
            mChannels[i].mpMemory = memory;
            int volume = (int)(gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mVolume * 127.0f);
            if (!mChannels[i].mpStream) {
                if (mChannels[i].mHasFiles == true) {
                    mChannels[i].mpStream = new ((cMemHeap*)0) SoundStream(
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mName, volume,
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mMaxRequests,
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mMaxChunks, mChannels[i].mSize, STREAM_TYPE_FILE,
                        memory);
                } else if (mChannels[i].mHasCrowd == true) {
                    mChannels[i].mpStream = new ((cMemHeap*)0) SoundStream(
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mName, volume,
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mMaxRequests,
                        gStreamChannelInfo[AUDIOMODE_BASEBALL][i].mMaxChunks, mChannels[i].mSize, STREAM_TYPE_CROWD,
                        memory);
                }
            }
            memory += mChannels[i].mSize;
        }
    }
}

// Closes the channels. Their memory stays.
void StreamPlayer::Stop()
{
    for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
        if (mChannels[i].mpStream) {
            mChannels[i].mpStream->FadeOut(0);
            delete mChannels[i].mpStream;
            mChannels[i].mpStream = 0;
        }
    }
}

// Closes the channels, frees their memory, and goes.
void StreamPlayer::Destroy()
{
    for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
        if (mChannels[i].mpStream) {
            mChannels[i].mpStream->FadeOut(0);
            delete mChannels[i].mpStream;
            mChannels[i].mpStream = 0;
        }
    }
    if (mpBuffer) {
        delete[] mpBuffer;
        mpBuffer = 0;
    }
    if (gStreamPlayer) {
        delete gStreamPlayer;
        gStreamPlayer = 0;
    }
}

// Opens the channels that a mode uses. The crowd channels open together, with the first of them.
int StreamPlayer::EnterMode(int mode)
{
    bool opened = false;
    bool missing = false;
    if (!mEnabled) {
        mModeStates[mode] = AUDIO_STATE_OFF;
    } else if (mModeStates[mode] < AUDIO_STATE_PARTIAL) {
        bool crowdOpened = false;
        for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
            if (gAudioModeInfo[mode].mStreamChannels[i] == true) {
                if (!mChannels[i].mpStream) {
                    missing = true;
                } else if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_FILE) {
                    opened = mChannels[i].mpStream->Open(STREAM_TYPE_FILE, mode);
                } else if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_CROWD && !crowdOpened) {
                    opened = mChannels[i].mpStream->Open(STREAM_TYPE_CROWD, mode);
                    crowdOpened = opened;
                }
            }
        }
        if (!opened && missing == true) {
            mModeStates[mode] = AUDIO_STATE_FAILED;
        } else if (!missing) {
            mModeStates[mode] = AUDIO_STATE_LOADED;
        } else {
            mModeStates[mode] = AUDIO_STATE_PARTIAL;
        }
        mState = AUDIO_STATE_NONE;
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[i];
                break;
            }
        }
    }
    return ToReportedState(mModeStates[mode]);
}

// Closes the mode's channels. Every channel that another mode in use needs is opened again, but for the mode that
// is left.
void StreamPlayer::LeaveMode(int mode)
{
    int i = 0;
    int j = 0;
    bool crowdOpened = false;
    if (mEnabled == true && mModeStates[mode] >= AUDIO_STATE_PARTIAL) {
        mModeStates[mode] = AUDIO_STATE_NONE;
        mState = AUDIO_STATE_NONE;
        for (i = 0; i < NUM_STREAM_CHANNELS; i++) {
            if (mChannels[i].mpStream) {
                if (gAudioModeInfo[mode].mStreamChannels[i] == true) {
                    mChannels[i].mpStream->Close();
                }
                for (j = 0; j < NUM_AUDIO_MODES; j++) {
                    if (mModeStates[j] >= AUDIO_STATE_PARTIAL && gAudioModeInfo[j].mStreamChannels[i] == true) {
                        if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_FILE) {
                            mChannels[i].mpStream->Open(STREAM_TYPE_FILE, mode);
                        } else if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_CROWD && !crowdOpened) {
                            crowdOpened = mChannels[i].mpStream->Open(STREAM_TYPE_CROWD, mode);
                        }
                        break;
                    }
                }
            }
        }
        for (j = 0; j < NUM_AUDIO_MODES; j++) {
            if (mModeStates[j] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[j];
                break;
            }
        }
    }
}

// Opens the channels of a mode that is in use once more, which drops everything on them.
void StreamPlayer::ReopenStreams(int mode)
{
    bool crowdOpened = false;
    if (mEnabled == true && mModeStates[mode] >= AUDIO_STATE_PARTIAL) {
        for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
            if (mChannels[i].mpStream && gAudioModeInfo[mode].mStreamChannels[i] == true) {
                if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_FILE) {
                    mChannels[i].mpStream->Open(STREAM_TYPE_FILE, mode);
                } else if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_CROWD && !crowdOpened) {
                    crowdOpened = mChannels[i].mpStream->Open(STREAM_TYPE_CROWD, mode);
                }
            }
        }
    }
}

// Whether the channel is open.
bool StreamPlayer::HasStream(int channel)
{
    return mChannels[channel].mpStream && mChannels[channel].mpStream->IsOpen();
}

// Keeps the lines of a set of recordings going.
void StreamPlayer::UpdateStream(int stream)
{
    if (IsReady() == true) {
        int channel = gStreamInfo[stream].mChannel;
        if (HasStream(channel) == true) {
            mChannels[channel].mpStream->UpdateSpeech(stream);
        }
    }
}

// Passes the setting on to the channel.
int StreamPlayer::SetGreedy(int channel, float greedy)
{
    int result = 0;
    if (IsReady() == true && HasStream(channel) == true) {
        result = mChannels[channel].mpStream->SetGreedy(greedy);
    }
    return result;
}

// The set of recordings that a channel played last, or -1.
int StreamPlayer::GetStream(int channel)
{
    int stream = -1;
    if (IsReady() == true && HasStream(channel) == true) {
        stream = mChannels[channel].mpStream->GetStream();
    }
    return stream;
}

// Plays a recording on the channel of its set.
int StreamPlayer::Play(int stream, int offset)
{
    if (IsReady()) {
        int channel = gStreamInfo[stream].mChannel;
        if (HasStream(channel)) {
            return mChannels[channel].mpStream->Play(stream, offset);
        }
    }
    return -1;
}

// The same for a recording that is in a file outside the set.
int StreamPlayer::PlayFile(int stream, const char* path, int offset)
{
    if (IsReady()) {
        int channel = gStreamInfo[stream].mChannel;
        if (HasStream(channel)) {
            return mChannels[channel].mpStream->PlayFile(stream, path, offset);
        }
    }
    return -1;
}

// Passes the volume on to the channel.
int StreamPlayer::SetVolume(int channel, int percent, int milliseconds)
{
    if (IsReady() == true && HasStream(channel) == true) {
        return mChannels[channel].mpStream->SetVolume(percent, milliseconds);
    }
    return 0;
}

// Plays a song of the menus.
int StreamPlayer::PlaySong(int song)
{
    int request = -1;
    if (IsReady() == true && HasStream(STREAM_CHANNEL_MUSIC) == true) {
        request = mChannels[STREAM_CHANNEL_MUSIC].mpStream->PlaySong(song);
    }
    return request;
}

// Fades a channel out. It is the music's channel that has to be open for this, whatever the channel.
void StreamPlayer::FadeOut(int channel, int milliseconds)
{
    if (IsReady() == true && HasStream(STREAM_CHANNEL_MUSIC) == true) {
        mChannels[channel].mpStream->FadeOut(milliseconds);
        mFading = true;
        mFadeUpdates = 0;
    }
}

// What the channel is doing.
int StreamPlayer::GetState(int channel)
{
    int state = STREAM_NO_CHANNEL;
    if (mChannels[channel].mpStream) {
        state = mChannels[channel].mpStream->GetState();
    }
    return state;
}

// How many files the channel still has to play, or -1.
int StreamPlayer::GetRequestCount(int channel)
{
    int count = -1;
    if (mChannels[channel].mpStream) {
        count = mChannels[channel].mpStream->GetRequestCount();
    }
    return count;
}

// While something fades, looks at the channels at every fifth update. One that has gone silent is stopped.
void StreamPlayer::Update()
{
    if (mEnabled == true && mFading == true) {
        bool fading = false;
        mFadeUpdates++;
        if (mFadeUpdates >= 5) {
            for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
                if (mChannels[i].mpStream) {
                    mChannels[i].mpStream->Update();
                    if (mChannels[i].mpStream->GetState() == STREAM_FADING) {
                        fading = true;
                        if (mChannels[i].mpStream->GetCurrentVolume() == 0) {
                            mChannels[i].mpStream->Stop();
                        }
                    }
                }
            }
            if (!fading) {
                mFading = false;
            }
            mFadeUpdates = 0;
        }
    }
}

// The memory that a channel for files needs: what the sound library keeps its lists in, and the buffer.
int StreamPlayer::GetBufferSize(int channel, int mode)
{
    return SNDSTRM_overhead(gStreamChannelInfo[mode][channel].mMaxRequests, gStreamChannelInfo[mode][channel].mMaxChunks)
           + gStreamChannelInfo[mode][channel].mSize;
}
