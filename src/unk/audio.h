#ifndef UNK_AUDIO_H
#define UNK_AUDIO_H

#include "Allocator/iallocator.h"
#include "common/animation/animactor.h"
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

class cSpeechDB;

class PlayState;

// What goes with a situation that the commentators may talk about. In progress: what the values mean
// depends on the situation.
union SpeechDetails
{
    // How a fielder caught the ball. The cCaughtEvent has it.
    struct Catch
    {
        cPlayer* mPlayer;
        int mKind;
        int mRunnerForced; // A runner is on the way to the base that the fielder throws to.
        int mUnk0C;
        float mUnk10;
        int mUnk14;
        int mUnk18;
        int mUnk1C;
        int mUnk20;
        int mUnk24;
        int mAfterWall; // The ball has just come off the wall or the ground beside the fielder.
        int mUnk2C;
        int mBallKind; // As SavedBall::mKind had it before the catch.
    };
    // How a fielder missed it.
    struct Miss
    {
        cPlayer* mPlayer;
        float mUnk04;
        int mKind;
        int mIsKind6;
        float mUnk10;
        int mUnk14;
        int mUnk18;
        int mUnk1C;
        int mUnk20;
    };

    // How an infielder stopped a ground ball.
    struct Stop
    {
        cPlayer* mPlayer;
        int mKind;
        float mUnk08;
        int mUnk0C;
        int mUnk10;
        int mUnk14;
        int mUnk18;
        int mUnk1C;
    };
    // How a fielder let the ball get away.
    struct Loss
    {
        cPlayer* mPlayer;
        cPlayer* mThrower;
        int mIsOverhead; // The ball was too high.
        int mPlay;       // What the ball was on: 2 a pitch, 3 a throw.
    };
    struct WildThrow
    {
        int mUnk00;
        int mUnk04;
    };
    struct Throw
    {
        cPlayer* mThrower;
        cPlayer* mReceiver;
        int mSpeed;
        int mUnk0C;
    };

    // An out, or something else that is known by a number.
    struct Out
    {
        int mIndex; // Among the outs of the half inning.
        int mUnk04;
    };

    struct Runner
    {
        cPlayer* mPlayer;
        int mBase;
    };
    struct Drop
    {
        cPlayer* mPlayer;
        int mUnk04;
    };
    struct Collision
    {
        cPlayer* mRunner;
        cPlayer* mCatcher;
    };
    // The ball hit someone.
    struct BallHit
    {
        cPlayer* mPlayer;
        float mSpeed; // In inches a second.
        int mUnk08;
        int mUnk0C;
    };

    struct Slide
    {
        int mUnk00;
        cPlayer* mThrower;
    };
    // A record that the batter or the pitcher is close to.
    struct Milestone
    {
        int mRecord;
        int mRemaining;
        int mUnk08;
        int mPlayerID;
    };
    struct TagUp
    {
        int mBase;
        int mRunners; // Who did.
    };
    struct Ejection
    {
        cPlayer* mPlayer;
        int mIsPitcher;
        int mIsBatter;
    };
    // Also two fielders who trade places.
    struct Substitution
    {
        cPlayer* mOut;
        cPlayer* mIn;
        int mPosition; // Of a double switch, the place in the batting order.
        int mUnk0C;
    };
    // How the defense stands now, and how it did.
    struct Defense
    {
        int mInfield;
        int mUnk04;
        int mOutfield;
        int mUnk0C;
        int mOldInfield;
        int mOldUnk14;
        int mOldOutfield;
        int mOldUnk1C;
        int mUnk20;
    };

    Slide mSlide;
    Milestone mMilestone;
    TagUp mTagUp;
    Ejection mEjection;
    Substitution mSubstitution;
    Defense mDefense;
    Out mOut;
    Runner mRunner;
    Drop mDrop;
    Collision mCollision;
    BallHit mBallHit;
    int mCount;
    int mFlag;
    int mUnk00;
    cPlayer* mPlayer;
    Catch mCatch;
    Miss mMiss;
    Stop mStop;
    Loss mLoss;
    WildThrow mWildThrow;
    Throw mThrow;
    int mBase;
    int mPosition; // Of a fielder.
};

// The kinds of situations that the rules for the lines look for.
enum
{
    SITUATION_FOUL = 0x10,
    SITUATION_PLAY_RESTART = 0x2A,
    SITUATION_HIT_BY_BALL = 0x48,
    SITUATION_PITCH_DODGED = 0x4E,
    SITUATION_BALL_LOST = 0x57
};

// Something that the commentators could talk about.
struct Situation
{
    int mKind;
    SpeechDetails mDetails;
    char mPad38[0x10];
};

// In progress. The part of the commentary that holds the limits between kinds of hits and plays. The one
// for the infield is kept in inches.
class Unk80048A10
{
public:
    Unk80048A10();
    virtual ~Unk80048A10();

    void StartGame();
    void SetCloseFoulDistance(float distance) { mCloseFoulDistance = distance; }
    void SetClosePlayOutDist(float distance) { mClosePlayOutDist = distance; }
    void SetEasyPlayOutDist(float distance) { mEasyPlayOutDist = distance; }
    void SetInField(float feet) { mInField = feet * 12.0f; }

    cSpeechDB* GetSpeechDB() const { return mSpeechDB; }
    void* GetUnkADC() const { return mUnkADC; }
    // Looks for a situation of a kind from a place in the list to older ones. -1 when there is none.
    int FindSituation(unsigned int from, int kind);
    int GetCurrentSituation() const { return mCurrentSituation; }

    Situation mSituations[35]; // The newest ones, in a ring.

private:
    int mCurrentSituation;
    char mPad9DC[8];
    float mCloseFoulDistance;
    float mClosePlayOutDist;
    float mEasyPlayOutDist;
    float mInField;
    char mPad9F4[0xA8];
    cSpeechDB* mSpeechDB;
    char mPadAA0[0x3C];
    void* mUnkADC;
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
    void Say(int situation, float time, SpeechDetails* details, PlayState* state, cTPScene* scene);
    void StopFor(cTPScene* scene);
    void Stop();

    void Enable() { mEnabled = true; }
    void StartGame() { mUnkFC.StartGame(); }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }
    cSpeechDB* GetSpeechDB() const { return mUnkFC.GetSpeechDB(); }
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
