// soundstream.h: one channel of streamed sound. The file's name and the class's are ours.
#ifndef SOUNDSTREAM_H
#define SOUNDSTREAM_H

#include "snd/sndo.h"
#include "common/audio/audio.h"

// Plays files from the disc through a buffer, one after another. A channel for the noise of the crowd
// only lends its buffer to the sound events.
class SoundStream
{
public:
    SoundStream(const char* name, int volume, int maxRequests, int maxChunks, int size, int type, void* memory);
    virtual ~SoundStream();

    bool Open(int type, int mode);
    bool SetGreedy(float greedy);
    bool Close();
    void Update();
    void UpdateSpeech(int stream);
    int Play(int stream, int offset);
    int PlayFile(int stream, const char* path, int offset);
    bool HasQueuedSpeech(int stream);
    bool SetVolume(int percent, int milliseconds);
    int PlaySong(int song);
    void FadeOut(int milliseconds);
    int GetState();
    int GetRequestCount();
    void Stop();
    void StopSounds();
    bool IsPlaying();
    int GetCurrentVolume();

    bool IsOpen() const { return mHandle != -1; }
    int GetStream() const { return mStream; }

private:
    int mHandle;
    void* mpMemory;
    int mSize;
    int mMaxChunks;
    int mMaxRequests;
    int mRequest;
    int mState;
    int mType;
    int mVolume;
    int mFadeTime;
    int mStream; // The set of recordings that was played last, or -1.
    // The sounds that run along with the speech and with the broadcast's music, or -1.
    int mSpeechSound;
    int mMusicSound;
    SNDSTREAMSTATUS mStatus;
    SNDREQUESTSTATUS mRequestStatus;
    SNDPLAYOPTS mPlayOptions;
};

// The debug menu's switches, one for each set of recordings.
extern bool gStreamEnabled[NUM_STREAMS];

#endif
