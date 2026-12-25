#ifndef AUDIO_H
#define AUDIO_H

#include "Allocator/iallocator.h"
#include "common/animation/animactor.h"
#include "gamelib/corelib/libnode.h"
#include "common/audio/commentary.h"
#include "common/audio/crowd.h"
#include "common/audio/soundbank.h"

class cPlayer;
class cSndMixer;
class SoundStream;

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

// They share two channels: the play-by-play has one, and all the others take turns on the second. The
// noise of the crowd has the other two.
enum
{
    STREAM_CHANNEL_SPEECH,
    STREAM_CHANNEL_MUSIC,
    STREAM_CHANNEL_CROWD,
    STREAM_CHANNEL_AMBIENT,
    NUM_STREAM_CHANNELS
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

// What is played through a channel.
enum
{
    STREAM_TYPE_FILE,
    STREAM_TYPE_CROWD
};

// How one mode uses one channel.
struct StreamChannelInfo
{
    char mName[20];
    float mVolume; // From 0 to 1.
    int mMaxRequests;
    int mMaxChunks;
    int mSize;
    int mType;
};

extern const StreamChannelInfo gStreamChannelInfo[NUM_AUDIO_MODES][NUM_STREAM_CHANNELS];

// Plays the sounds that are streamed from the disc.
class StreamPlayer
{
public:
    StreamPlayer();
    ~StreamPlayer();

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
    void ReopenStreams(int mode);
    // Sets how full a stream's buffer has to be before its reads are no longer urgent, as a part of
    // the buffer from 0 to 1. Gives 1 when that worked.
    int SetGreedy(int channel, float greedy);
    bool HasStream(int channel);
    int PlaySong(int song);
    int GetRequestCount(int channel);
    int GetBufferSize(int channel, int mode);

    void Enable() { mEnabled = true; }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }

private:
    struct Channel
    {
        SoundStream* mpStream;
        int mSize;
        char* mpMemory;
        bool mHasFiles;
        bool mHasCrowd;
    };

    bool mEnabled;
    bool mFading;
    int mFadeUpdates; // Since the fading streams were last looked at.
    int mModeStates[NUM_AUDIO_MODES];
    int mState;
    Channel mChannels[NUM_STREAM_CHANNELS];
    char* mpBuffer;
};

enum
{
    NUM_SONGS = 9
};

// Where a song comes from.
enum
{
    SONG_SOURCE_STREAM,
    SONG_SOURCE_LOOP, // A short piece of it, from a sound bank.
    SONG_SOURCE_UNK2  // The home run derby asks for it as a game starts. Nothing plays it.
};

// How far a song has come.
enum
{
    SONG_IDLE,
    SONG_STARTING,
    SONG_UNK2, // No song gets this state.
    SONG_PLAYING,
    SONG_STOPPING,
    SONG_DONE,
    SONG_OFF // The user has taken it out of the list.
};

// The files of one song.
struct SongFiles
{
    char mSong[33];
    char mLoop[33];
};

extern const SongFiles gSongFiles[NUM_SONGS];
extern const int gSongIds[NUM_SONGS];

// Plays the songs of the menus and minigames, in an order of its own, and tells the nodes linked to it
// when a new one starts.
class SongPlayer : public cLibNodeUser
{
public:
    SongPlayer();
    virtual ~SongPlayer();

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
    void StartCurrentSong();
    void StartStream(int song);
    void StartLoop(int song);
    void CheckSongEnd();
    void CheckSongStopped();
    void ShuffleOrder();
    int FindNextInOrder();
    int GetCurrentSongId();

    void Enable() { mEnabled = true; }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }

private:
    struct Song
    {
        int mState;
        int mHandle;
        int mSource;
    };

    Song mSongs[NUM_SONGS];
    int mVolume;
    bool mEnabled;
    int mOrder[NUM_SONGS];
    int mPosition; // In mOrder.
    int mCurrentSong;
    SoundBank mLoopBank;
    int mModeStates[NUM_AUDIO_MODES];
    int mState;
    int mUpdates; // Since the end of the song was last looked for.
};

// The banks that hold the names of the players, the teams and the ballpark in a game: for the play-by-play
// (pbp), and for the stadium announcer (pa).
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
    // The recordings of one name.
    struct Bank
    {
        Bank() : mHandle(-1), mOffset(0), mpHeader(0) {}

        int mHandle; // The speech library's, or -1.
        int mOffset; // Where they start in the file.
        char* mpHeader;
    };

    enum
    {
        ROSTER_SIZE = 25,
        MAX_PLAYERS = 2 * ROSTER_SIZE,
        MAX_PBP_PLAYER_BANKS = 200,
        MAX_TEAM_BANKS = 2,
        MAX_STADIUM_BANKS = 2
    };

    void FindPlayers();
    bool LoadBank(const char* name, void* archive, Bank* bank);
    void* LoadArchiveHeader(const char* path);
    void LoadPbpPlayers();
    void LoadPaPlayers();
    void LoadPbpTeams();
    void LoadPaTeams();
    void LoadPbpStadiums();
    void UnloadBank(Bank* bank);

    int mNumPlayers;
    int* mpPlayers; // The numbers of their names, in order.
    int mNumPbpPlayers;
    Bank* mpPbpPlayers;
    int mNumPbpTeams;
    Bank* mpPbpTeams;
    int mNumPaPlayers;
    Bank* mpPaPlayers;
    int mNumPaTeams;
    Bank* mpPaTeams;
    int mNumPbpStadiums;
    Bank* mpPbpStadiums;
    int mUnk30;
    int mUnk34;
    bool mLoaded;
    int mBytes; // What the banks take up in memory.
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

// What PlayCrowdReaction has the crowd do.
enum eCrowdReaction
{
    REACTION_CHEER,
    REACTION_CHEER_APPLAUSE,
    REACTION_OH,
    REACTION_BOO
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
extern StreamPlayer* gStreamPlayer;
extern SongPlayer* gSongPlayer;

extern int gAudioMode;
extern int gAudioStartDelay;
extern const int gCrowdReactionKinds[4];

#endif
