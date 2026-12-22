#ifndef UNK_AUDIO_H
#define UNK_AUDIO_H

#include "Allocator/iallocator.h"
#include "common/animation/animactor.h"
#include "unk/commentary.h"
#include "unk/crowd.h"
#include "unk/soundbank.h"

class cPlayer;
class cSndMixer;

// Gives the sound library's event system its memory, from a heap of its own.
class cMVPCsisAllocator : public EA::Allocator::IAllocator
{
public:
    cMVPCsisAllocator();
    virtual ~cMVPCsisAllocator();
    virtual void* Alloc(size_t size, const EA::TagValuePair& flags);
    virtual void Free(void* block, size_t size);
    virtual int AddRef();
    virtual int Release();

    static cMVPCsisAllocator* Get();
    void Destroy();

private:
    int mMemoryClass;
    void* mpPool;
};

// They share two channels: the play-by-play has one, and all the others take turns on the second.
enum
{
    STREAM_CHANNEL_SPEECH,
    STREAM_CHANNEL_MUSIC
};

// What a channel is doing.
enum
{
    STREAM_STOPPED,
    STREAM_PLAYING,
    STREAM_FADING,
    STREAM_NO_CHANNEL
};

// The files of one set of recordings, and how they are streamed.
struct StreamInfo
{
    char mName[21];
    char mBankList[35];    // The size of each bank's header, and where it is.
    char mSampleList[35];  // The same for its samples.
    char mBankHeaders[35];
    char mSamples[35];
    char mEvents[35];      // What the speech library can say with them.
    int mSpeechChannel;
    int mHoldTime;
    int mUnkCC;
    int mUnkD0;
    int mChannel;
};

extern const StreamInfo gStreamInfo[NUM_STREAMS];

// The debug menu's switches, one for each set of recordings.
extern bool gStreamEnabled[NUM_STREAMS];

// In progress. Plays the sounds that are streamed from the disc.
class StreamPlayer
{
public:
    static StreamPlayer* Get();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    void Update();
    void Stop();
    void Destroy();
    void UpdateStream(int stream);
    int Play(int stream, int offset);
    int PlayFile(int stream, const char* path, int offset);
    int SetVolume(int channel, int percent, int milliseconds);
    int GetStream(int channel);
    void FadeOut(int channel, int milliseconds);
    int GetState(int channel);
    void Unk8005C250(int mode);
    // Sets how full a stream's buffer has to be before its reads are no longer urgent, as a part of
    // the buffer from 0 to 1. Gives 1 when that worked.
    int SetGreedy(int channel, float greedy);

    void Enable() { mEnabled = true; }

private:
    bool mEnabled;
};

// In progress. Plays the songs of the menus and minigames.
class SongPlayer
{
public:
    static SongPlayer* Get();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    void Update();
    void Destroy();
    void Play(int source);
    void Stop(int source);
    void SetSongOn(int song, bool on);
    bool IsSongOn(int song); // 0x8005B9B0
    void PlayNext(int source); // 0x8005B9D4
    void SetVolume(int percent);

    void Enable() { mEnabled = true; }

private:
    char mPad00[0x7C];
    bool mEnabled;
};

// In progress. The banks that hold the players' names for the commentary.
class PlayerNames
{
public:
    PlayerNames();
    ~PlayerNames();
    int GetBankCount();
    void Load();
    void Unload();
    // The stream that a bank of names is played on, or -1, and where its recordings are.
    int Find(int bank, int* offset, const char** path);

private:
    char mPad00[0x40];
};

// The game's audio as a whole. Each part of the game enters a mode, which loads what that mode needs,
// and leaves it again.
class AudioSystem : public cAnimClient
{
public:
    AudioSystem();
    virtual ~AudioSystem();
    virtual void ClientSlot5();
    virtual void Update();

    static AudioSystem* Get();
    void Destroy();
    void Enable();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    bool Init();
    void AddState(int* total, int state);
    bool IsModeReady(int mode);
    bool SetUpOutput();
    bool SetUpVoices();
    bool IsEnabled();

private:
    struct Mode
    {
        int mState;
        int mUsers;
    };

    Mode mModes[NUM_AUDIO_MODES];
    void* mpHeap; // The sound library's memory.
    bool mEnabled;
    bool mInitialized;
};

// What the menus and the minigames use to make sounds.
class FrontendAudio
{
public:
    FrontendAudio();
    ~FrontendAudio();

    static void Create();
    static FrontendAudio* Get();
    static void Destroy();
    void EnterFrontend();
    void LeaveFrontend();
    void Update();
    void Play(int sound);
    float GetGroupVolume(int group);
    void SetGroupVolume(int group, float volume, bool save);
    void StartCrowd(float attendance);
    void StopCrowd();
    void PlayCrowdReaction(int reaction, int parm, int force);
    void SetSongs(int mask);
    void SetCrowdIntensity(float intensity);

private:
    cSndMixer* mpMixer;
    bool mMusicOff;
    bool mSoundOff;
    int mReactionDelay; // Updates left before the crowd reacts in the same way again.
    int mReactionKind;
};

extern cMVPCsisAllocator* gCsisAllocator;
extern AudioSystem* gAudioSystem;
extern FrontendAudio* gFrontendAudio;
extern PlayerNames* gPlayerNames;

extern int gAudioMode;
extern int gAudioStartDelay;
extern const int gCrowdReactionKinds[4];

#endif
