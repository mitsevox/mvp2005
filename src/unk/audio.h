#ifndef UNK_AUDIO_H
#define UNK_AUDIO_H

#include "Allocator/iallocator.h"
#include "common/animation/animactor.h"
#include "unk/sndmixer.h"
#include "unk/soundbank.h"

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
        bool ready = false;
        if (mEnabled == true) {
            ready = mState >= AUDIO_STATE_PARTIAL;
        }
        return ready;
    }
    bool HasUnk74() const { return IsReady() && mUnk74; }

    static void SetLimit(float& limit, float value) { limit = value; }
    static void SetLimitInInches(float& limit, float feet) { limit = feet * 12.0f; }
    void SetCloseFoulDistance(float distance) { SetLimit(mCloseFoulDistance, distance); }
    void SetClosePlayOutDist(float distance) { SetLimit(mClosePlayOutDist, distance); }
    void SetEasyPlayOutDist(float distance) { SetLimit(mEasyPlayOutDist, distance); }
    void SetInField(float distance) { SetLimitInInches(mInField, distance); }

private:
    char mPad00[0x74];
    int mUnk74;
    char mPad78[0x7C];
    bool mEnabled;
    char mPadF8[0x9E8];
    float mCloseFoulDistance;
    float mClosePlayOutDist;
    float mEasyPlayOutDist;
    float mInField;
    char mPadAF0[0x110];
    int mState;
};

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

    void Enable() { mEnabled = true; }

private:
    bool mEnabled;
};

// In progress. The sounds of the crowd in the stands.
class CrowdSounds
{
public:
    static CrowdSounds* Get();
    void Start();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    void Update();
    void Destroy();
    void StartNoise(int mode);
    void StopNoise(bool stopGameStart);
    void SetIntensity(float intensity, bool apply);

    void Enable() { mEnabled = true; }

private:
    char mPad00[0x5288];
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
    bool mSongsOff;
    bool mSoundsOff;
    int mReactionDelay; // Updates left before the crowd reacts in the same way again.
    int mReactionKind;
};

extern cMVPCsisAllocator* gCsisAllocator;
extern AudioSystem* gAudioSystem;
extern FrontendAudio* gFrontendAudio;
extern PlayerNames* gPlayerNames;

extern int gAudioMode;
extern int gAudioUpdateDelay;
extern bool gCrowdSoundsReady;
extern const int gCrowdReactionKinds[4];

#endif
