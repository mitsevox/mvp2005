#ifndef UNK_AUDIO_H
#define UNK_AUDIO_H

#include "Allocator/iallocator.h"
#include "common/animation/animactor.h"
#include "unk/crowd.h"
#include "unk/soundbank.h"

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

// In progress. The part of the commentary that holds the limits between kinds of hits and plays. The one
// for the infield is kept in inches.
class Unk80048A10
{
public:
    Unk80048A10();
    virtual ~Unk80048A10();

    void SetCloseFoulDistance(float distance) { mCloseFoulDistance = distance; }
    void SetClosePlayOutDist(float distance) { mClosePlayOutDist = distance; }
    void SetEasyPlayOutDist(float distance) { mEasyPlayOutDist = distance; }
    void SetInField(float feet) { mInField = feet * 12.0f; }

private:
    char mPad000[0x9E4];
    float mCloseFoulDistance;
    float mClosePlayOutDist;
    float mEasyPlayOutDist;
    float mInField;
    char mPad9F4[0xEC];
};

// In progress. Picks the lines the commentators say and queues them.
class Commentary
{
public:
    static Commentary* Get();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    void Destroy();
    void Update(int mode);
    void SetVolume(int volume, int percent);

    void Enable() { mEnabled = true; }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }
    bool HasUnk74() const { return IsReady() && mUnk74; }

    void SetCloseFoulDistance(float distance) { mUnkFC.SetCloseFoulDistance(distance); }
    void SetClosePlayOutDist(float distance) { mUnkFC.SetClosePlayOutDist(distance); }
    void SetEasyPlayOutDist(float distance) { mUnkFC.SetEasyPlayOutDist(distance); }
    void SetInField(float feet) { mUnkFC.SetInField(feet); }

private:
    char mPad00[0x74];
    int mUnk74;
    char mPad78[0x7C];
    bool mEnabled;
    char mPadF8[4];
    Unk80048A10 mUnkFC;
    char mPadBE0[0x20];
    int mState;
};

// The sets of recordings that are streamed from the disc. EA's names, from gStreamInfo.
enum
{
    STREAM_PBP_SPEECH,
    STREAM_PA_SPEECH,
    STREAM_CHANTS,
    STREAM_BROADCAST_MUSIC,
    STREAM_RALLY,
    STREAM_HOMERUN_SFX,
    STREAM_PLAYER_CHATTER,
    STREAM_STADIUM_SPEC_SFX,
    NUM_STREAMS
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
    char mPaths[5][35];
    int mSpeechChannel;
    int mHoldTime;
    int mUnkCC;
    int mUnkD0;
    int mChannel;
};

extern const StreamInfo gStreamInfo[NUM_STREAMS];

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
    int GetStream(int channel);
    void FadeOut(int channel, int milliseconds);
    int GetState(int channel);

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
    void SetVolume(int percent);

    void Enable() { mEnabled = true; }

private:
    char mPad00[0x7C];
    bool mEnabled;
};

// In progress. Holds three objects and updates each in turn; what they are is not known yet.
class GameSounds
{
public:
    static GameSounds* Get();
    void Start();
    void Destroy();
    void Update();

    void Enable() { mEnabled = true; }

private:
    char mPad00[0x34];
    bool mEnabled;
};

// In progress. The banks that hold the players' names for the commentary.
class PlayerNames
{
public:
    ~PlayerNames();
    void Load();
    void Unload();
};

// The game's audio as a whole. Each part of the game enters a mode, which loads what that mode needs,
// and leaves it again.
class AudioSystem : public cAnimClient
{
public:
    AudioSystem();
    virtual ~AudioSystem();
    virtual void ClientSlot5();

    static AudioSystem* Get();
    void Destroy();
    void Enable();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    static void ShowTimer();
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
