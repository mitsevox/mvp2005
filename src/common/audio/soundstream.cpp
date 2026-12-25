// One channel of streamed sound: queues files from the disc with the sound library, fades them out and
// tells what they are doing. The file's name is ours.
#include "common/audio/soundstream.h"

#include "common/audio/audiotables.h"
#include "common/audio/commentary.h"
#include "common/audio/crowd.h"
#include "spch/spch.h"

// Gives the sound events the memory that they stream through.
extern "C" int SNDAEMS_streaminit(void* memory, int size, int numStreams);
extern "C" int SNDSTRM_setgreedylevel(int sndstreamhandle, int level);

// The debug menu's cut of the crowd's memory, in kilobytes.
extern int gReduceStreamBufferSize;

// What the sound library says of a request.
enum
{
    REQUEST_QUEUED,
    REQUEST_LOADING,
    REQUEST_PLAYING
};

// A file is as good as over when this much of it is left, in milliseconds.
static const int kFileEndTime = 200;

// The channel is only opened once a mode needs it.
SoundStream::SoundStream(const char* name, int volume, int maxRequests, int maxChunks, int size, int type,
                         void* memory)
{
    mHandle = -1;
    mpMemory = memory;
    mSize = size;
    mMaxChunks = maxChunks;
    mMaxRequests = maxRequests;
    mRequest = -1;
    mState = STREAM_NO_CHANNEL;
    mType = type;
    mVolume = 0;
    mFadeTime = 0;
    mStream = -1;
    mSpeechSound = -1;
    mMusicSound = -1;
    SNDplaysetdef(&mPlayOptions);
    mPlayOptions.vol = volume > 127 ? 127 : volume < 0 ? 0 : volume;
}

// Gives the channel's memory to the sound library: as a stream of files, or to the crowd's sound events,
// which get the memory of all the crowd channels at once.
bool SoundStream::Open(int type, int mode)
{
    bool result = false;
    if (mpMemory) {
        FadeOut(0);
        Close();
        if (type == STREAM_TYPE_FILE) {
            mHandle = SNDSTRM_create(&mPlayOptions, mMaxRequests, mMaxChunks, mpMemory, mSize);
        } else {
            int size = 0;
            int count = 0;
            for (int i = 0; i < NUM_STREAM_CHANNELS; i++) {
                if (gStreamChannelInfo[mode][i].mType == STREAM_TYPE_CROWD) {
                    count++;
                    size += gStreamChannelInfo[mode][i].mSize;
                }
            }
            if (SNDAEMS_streaminit(mpMemory, size - gReduceStreamBufferSize * 1024, count) >= 0) {
                mHandle = 0;
            }
        }
        if (mHandle >= 0) {
            result = true;
            mState = STREAM_STOPPED;
        }
    }
    return result;
}

// Sets how full the buffer has to be before its reads are no longer urgent, as a part of it from 0 to 1.
bool SoundStream::SetGreedy(float greedy)
{
    bool result = false;
    if (mType == STREAM_TYPE_FILE) {
        result = SNDSTRM_setgreedylevel(mHandle, greedy * mSize) >= 0;
    }
    return result;
}

// Stops what is played and gives the channel back.
bool SoundStream::Close()
{
    if (mType == STREAM_TYPE_FILE) {
        SNDSTRM_purge(mHandle);
        SNDSTRM_destroy(mHandle);
        mHandle = -1;
        mState = STREAM_NO_CHANNEL;
    } else {
        mHandle = -1;
        mState = STREAM_NO_CHANNEL;
    }
    return true;
}

// The memory belongs to the stream player.
SoundStream::~SoundStream()
{
    Close();
}

// Stops the sounds that run along with a file shortly before it ends.
void SoundStream::Update()
{
    if (mType == STREAM_TYPE_FILE && mHandle > -1) {
        SNDSYS_entercritical();
        if (SNDSTRM_status(mHandle, &mStatus) >= 0) {
            SNDSYS_leavecritical();
            if (mStatus.outstandingrequests > 0) {
                SNDSYS_entercritical();
                SNDSTRM_requeststatus(mStatus.currentrequest, &mRequestStatus);
                SNDSYS_leavecritical();
                if (mRequestStatus.state == REQUEST_PLAYING && mRequestStatus.timetoend <= kFileEndTime) {
                    StopSounds();
                }
            }
        } else {
            SNDSYS_leavecritical();
        }
    }
}

// Starts the next line that the speech library has waiting, once the last one is as good as over.
void SoundStream::UpdateSpeech(int stream)
{
    if (mType == STREAM_TYPE_FILE && HasQueuedSpeech(stream) && mHandle >= 0) {
        bool isFree = false;
        SNDSYS_entercritical();
        if (SNDSTRM_status(mHandle, &mStatus) >= 0) {
            SNDSYS_leavecritical();
            if (mStatus.outstandingrequests == 0) {
                isFree = true;
            } else if (mStatus.outstandingrequests == 1) {
                SNDSYS_entercritical();
                SNDSTRM_requeststatus(mStatus.currentrequest, &mRequestStatus);
                SNDSYS_leavecritical();
                if (mRequestStatus.state == REQUEST_PLAYING) {
                    isFree = mRequestStatus.timetoend <= kFileEndTime;
                }
            }
            if (isFree == true) {
                int channel = gStreamInfo[stream].mSpeechChannel;
                if (iSPCH_GetQueuedEventCount(channel)) {
                    SPCH_Choose(channel);
                    SPCH_Play(channel);
                }
            }
        } else {
            SNDSYS_leavecritical();
        }
    }
}

// Plays a recording from a set's own file, starting at offset, at the volume of the set. Gives the
// request's handle, or a number below 0. The speech and the broadcast's music each have a sound that
// starts with them.
int SoundStream::Play(int stream, int offset)
{
    int request = -1;
    if (mType == STREAM_TYPE_FILE) {
        if (mHandle < 0) {
            return -1;
        }
        request = SNDSTRM_queuefile(mHandle, gStreamInfo[stream].mHoldTime, (char*)gStreamInfo[stream].mSamples, offset);
        mState = STREAM_PLAYING;
        SetVolume(Commentary::Get()->GetVolume(stream), 0);
        if (request < 0) {
            return request;
        }
        StopSounds();
        mStream = stream;
        if (stream == STREAM_PBP_SPEECH) {
            mSpeechSound = SoundBankManager::Get()->Play(SOUND_speech, 0, 0, 0, 0);
        } else if (stream == STREAM_BROADCAST_MUSIC) {
            mMusicSound = SoundBankManager::Get()->Play(SOUND_broadcast_music, 0, 0, 0, 0);
        }
        mRequest = request;
    }
    return request;
}

// The same for a recording that is in a file outside the set.
int SoundStream::PlayFile(int stream, const char* path, int offset)
{
    int request = -1;
    if (mType == STREAM_TYPE_FILE) {
        if (mHandle < 0) {
            return -1;
        }
        request = SNDSTRM_queuefile(mHandle, gStreamInfo[stream].mHoldTime, (char*)path, offset);
        mState = STREAM_PLAYING;
        SetVolume(Commentary::Get()->GetVolume(stream), 0);
        if (request < 0) {
            return request;
        }
        StopSounds();
        mStream = stream;
        if (stream == STREAM_PBP_SPEECH) {
            mSpeechSound = SoundBankManager::Get()->Play(SOUND_speech, 0, 0, 0, 0);
        } else if (stream == STREAM_BROADCAST_MUSIC) {
            mMusicSound = SoundBankManager::Get()->Play(SOUND_broadcast_music, 0, 0, 0, 0);
        }
        mRequest = request;
    }
    return request;
}

// Whether the speech library has a line waiting for the set.
bool SoundStream::HasQueuedSpeech(int stream)
{
    if (mType == STREAM_TYPE_FILE) {
        bool result = false;
        if (mHandle > -1 && gStreamInfo[stream].mSpeechChannel > -1
            && iSPCH_GetQueuedEventCount(gStreamInfo[stream].mSpeechChannel)) {
            result = true;
        }
        return result;
    }
    return false;
}

// Goes to a volume, at once or over a time. A channel that is fading out keeps on fading. Gives whether
// the sound library took it.
bool SoundStream::SetVolume(int percent, int milliseconds)
{
    int result = -1;
    if (mType == STREAM_TYPE_FILE) {
        mFadeTime = milliseconds;
        if (mState != STREAM_FADING) {
            percent = percent * 127 / 100;
            if (percent < 0) {
                percent = 0;
            }
            if (percent > 127) {
                percent = 127;
            }
            mVolume = percent;
            SNDSYS_entercritical();
            if (milliseconds <= 0) {
                float volume = percent / 127.0f;
                result = SNDSTRM_setvol(mHandle, Snd::CHANNEL_ALL, volume);
            } else {
                result = SNDSTRM_autovol(mHandle, milliseconds, percent);
            }
            SNDSYS_leavecritical();
        }
    }
    if (result >= 0) {
        mPlayOptions.vol = percent;
        return true;
    }
    return false;
}

// Plays one of the menus' songs. Gives the request's handle, or a number below 0.
int SoundStream::PlaySong(int song)
{
    int request = -1;
    if (mType == STREAM_TYPE_FILE && mHandle >= 0 && mState != STREAM_NO_CHANNEL) {
        request = SNDSTRM_queuefile(mHandle, 100, (char*)gSongFiles[song].mSong, 0);
        if (request < 0) {
            mState = STREAM_STOPPED;
        } else {
            mState = STREAM_PLAYING;
            mRequest = request;
            mStream = -1;
        }
    }
    return request;
}

// Fades to silence. With no time to do it in, the files are dropped at once. The crowd just stops.
void SoundStream::FadeOut(int milliseconds)
{
    if (mType == STREAM_TYPE_FILE) {
        if (mState != STREAM_NO_CHANNEL) {
            SetVolume(0, milliseconds);
            if (mState == STREAM_PLAYING) {
                mState = STREAM_FADING;
            }
            if (milliseconds == 0 && IsPlaying() == true) {
                Stop();
            } else {
                StopSounds();
            }
        }
    } else {
        CrowdSounds::Get()->StopNoise(true);
    }
}

// Works out what the channel is doing. One that has faded to silence is stopped.
int SoundStream::GetState()
{
    if (mState != STREAM_NO_CHANNEL) {
        if (!IsPlaying()) {
            mState = STREAM_STOPPED;
        } else if (mState != STREAM_FADING) {
            mState = STREAM_PLAYING;
        } else if (mType == STREAM_TYPE_FILE) {
            SNDSYS_entercritical();
            if (SNDSTRM_getprogvol(mHandle) <= 0) {
                SNDSYS_leavecritical();
                Stop();
            } else {
                SNDSYS_leavecritical();
            }
        }
    }
    return mState;
}

// How many files are waiting or playing, or -1.
int SoundStream::GetRequestCount()
{
    int count = -1;
    if (mType == STREAM_TYPE_FILE) {
        SNDSYS_entercritical();
        if (SNDSTRM_status(mHandle, &mStatus) >= 0) {
            count = mStatus.outstandingrequests;
        }
        SNDSYS_leavecritical();
    }
    return count;
}

// Drops every file.
void SoundStream::Stop()
{
    if (mType == STREAM_TYPE_FILE) {
        SNDSTRM_purge(mHandle);
        mState = STREAM_STOPPED;
        SetVolume(mVolume, mFadeTime);
        StopSounds();
    }
}

// Stops the sound that runs along with the set that was played last.
void SoundStream::StopSounds()
{
    if (mStream == STREAM_PBP_SPEECH) {
        if (mSpeechSound > -1) {
            SoundBankManager::Get()->StopEvent(SOUND_speech, mSpeechSound, 0, 0, 0, 0);
            mSpeechSound = -1;
        }
    } else if (mStream == STREAM_BROADCAST_MUSIC) {
        if (mMusicSound > -1) {
            SoundBankManager::Get()->StopEvent(SOUND_broadcast_music, mMusicSound, 0, 0, 0, 0);
            mMusicSound = -1;
        }
    }
}

// Whether the sound library still has a file to play.
bool SoundStream::IsPlaying()
{
    bool result = false;
    if (mType == STREAM_TYPE_FILE) {
        SNDSYS_entercritical();
        if (SNDSTRM_status(mHandle, &mStatus) >= 0) {
            if (SNDSTRM_requeststatus(mStatus.currentrequest, &mRequestStatus) >= 0) {
                SNDSYS_leavecritical();
                if (mRequestStatus.state == REQUEST_QUEUED || mRequestStatus.state == REQUEST_PLAYING
                    || mRequestStatus.state == REQUEST_LOADING) {
                    result = true;
                }
            } else {
                SNDSYS_leavecritical();
            }
        } else {
            SNDSYS_leavecritical();
        }
    }
    return result;
}

// How loud the channel is just now, while it fades too.
int SoundStream::GetCurrentVolume()
{
    int volume = 0;
    if (mType == STREAM_TYPE_FILE && mHandle >= 0) {
        SNDSYS_entercritical();
        volume = SNDSTRM_getprogvol(mHandle);
        SNDSYS_leavecritical();
    }
    return volume;
}
