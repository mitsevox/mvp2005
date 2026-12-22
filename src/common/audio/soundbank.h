#ifndef UNK_SOUNDBANK_H
#define UNK_SOUNDBANK_H

#include "snd/sndo.h"
#include "common/audio/sounds.h"
#include "common/audio/volumes.h"

// How far a part of the audio has come with loading its files. The values are the game's, the
// names ours.
enum
{
    AUDIO_STATE_OFF = -3,
    AUDIO_STATE_FAILED = -2,
    AUDIO_STATE_NONE = -1,
    AUDIO_STATE_PARTIAL = 0,
    AUDIO_STATE_LOADED = 1
};

// The parts of the game that need different sounds. EA's names, from gAudioModeInfo.
enum
{
    AUDIOMODE_FE,
    AUDIOMODE_BMG,
    AUDIOMODE_SPLITSCREENDERBY,
    AUDIOMODE_BASEBALL,
    AUDIOMODE_FE_TITLE,
    AUDIOMODE_PMG,
    AUDIOMODE_CREATE_BALLPARK,
    AUDIOMODE_FMG,
    NUM_AUDIO_MODES
};

// The sound banks. EA's names, from gSoundBankInfo.
enum
{
    bank_ump,
    bank_fe,
    bank_baseball_sfx,
    bank_pause_sfx,
    bnk_common_sfx,
    bank_vendor,
    bank_bat_ditty,
    bank_heckle_a,
    bank_heckle_b,
    bank_heckle_c,
    bank_heckle_d,
    bank_heckle_e,
    bank_baseball_crowd,
    bnk_common_crowd,
    bnk_batmini,
    bnk_ptcmini,
    bank_vndrcbp,
    bank_minicmn,
    NUM_SOUND_BANKS
};

// How full the ballpark sounds. The debug menu lists the four levels as Full Capacity Crowd,
// 3 Quarters Crowd, Half Capacity Crowd and Quarter Capacity Crowd.
enum CrowdLevel
{
    CROWD_LEVEL_NONE = -1,
    CROWD_LEVEL_FULL,
    CROWD_LEVEL_3_QUARTERS,
    CROWD_LEVEL_HALF,
    CROWD_LEVEL_QUARTER,
    NUM_CROWD_LEVELS
};

// One bank of sounds in memory: a plain SND bank, or an AEMS module bank, which can stream its long
// sounds from a second file.
class SoundBank
{
public:
    enum Type
    {
        TYPE_NONE = -1,
        TYPE_SND = 0,
        TYPE_AEMS = 1
    };

    SoundBank();
    virtual ~SoundBank();

    bool Load(const char* path, int type, const char* streamPath, int streamOffset);
    void Unload();

    bool IsLoaded() const { return mLoaded; }
    int GetHandle() const { return mHandle; }
    bool IsUsedByMode(int mode) const { return mUsedByMode[mode]; }
    void SetUsedByMode(int mode, bool used) { mUsedByMode[mode] = used; }

private:
    static void* AllocHeader(void* bank, int size, int flags);
    bool AddSndBank(void** file, const char* path);
    bool AddAemsBank(void** file, const char* path, const char* streamPath, int streamOffset);

    // What the sound library still needs of the file once the bank is added.
    void* mpHeader;
    int mHandle;
    bool mLoaded;
    int mType;
    const char* mpPath;
    bool mUsedByMode[NUM_AUDIO_MODES];
    int mFileSize;
};

// Loads the sound banks that each part of the game needs, and plays their sounds.
class SoundBankManager
{
public:
    SoundBankManager();
    ~SoundBankManager();

    static SoundBankManager* Get();
    void LoadPermanentBanks();
    void Destroy();
    int EnterMode(int mode);
    void UnloadModeBanks(int mode);
    void UnloadBank(int bank);
    int LoadModeBanks(int mode);
    void LoadBankForCrowd(int bank, int crowdLevel);
    bool LoadBank(int bank);
    void LeaveMode(int mode);
    int Play(int sound, int parm1, int parm2, int parm3, int parm4);
    int PlaySndBankSound(int sound);
    int GetBankHandle(int bank);
    void SetPlayOptions(int sound);
    void SetVolume(int percent, int volume);
    int StartEvent(int sound, int parm1, int parm2, int parm3, int parm4);
    void UpdateEvent(int sound, int slot, int parm1, int parm2, int parm3, int parm4);
    void StopEvent(int sound, int slot, int parm1, int parm2, int parm3, int parm4);
    void RegisterInterfaces();
    void SetMasterVolume(int percent);
    void UnloadGameBanks();

    void Enable() { mEnabled = true; }
    bool AreInterfacesRegistered() const { return mInterfacesRegistered; }
    int GetCommonCrowdLevel() const { return mCommonCrowdLevel; }
    bool IsReady() const
    {
        return mEnabled == true && mState >= AUDIO_STATE_PARTIAL;
    }

private:
    SoundBank mBanks[NUM_SOUND_BANKS];
    int mVolumes[NUM_SOUND_VOLUMES];
    bool mEnabled;
    void* mpInterfaces;
    void* mpAems1Interfaces;
    bool mInterfacesRegistered;
    int mModeStates[NUM_AUDIO_MODES];
    int mState;
    // The crowd levels that the two crowd banks in memory are for.
    int mCommonCrowdLevel;
    int mBaseballCrowdLevel;
    SNDPLAYOPTS mPlayOptions;
};

// What the game knows about one sound bank.
struct SoundBankInfo
{
    char mName[20];
    char mPath[28];
    bool mNotInMode[NUM_AUDIO_MODES]; // The bank is unloaded when the mode starts.
    int mAlternate;                   // The bank to use when this one can't be loaded, or -1.
    int mType;
    bool mStreams;
    char mStreamPath[28];
    int mStreamOffset;
};

// What one part of the game needs from the audio.
struct AudioModeInfo
{
    char mName[32];
    bool mUsesSoundBanks;
    bool mUsesCommentary;
    bool mUsesStreams;
    int mUnk2C;
    bool mUsesSongs;
    bool mUsesCrowd;
    bool mBanks[NUM_SOUND_BANKS];
    bool mStreams[8]; // As many as NUM_STREAMS.
    bool mStreamChannels[4]; // As many as NUM_STREAM_CHANNELS.
};

// Where one sound comes from.
struct SoundInfo
{
    int mUnk0;
    int mUnk4;
    int mPatch;
    int mBank;
    int mAlternatePatch; // Its patch in the bank's alternate.
    int mVolume;
};

// The files of the two crowd banks at one crowd level.
struct CrowdBankPaths
{
    char mCommon[27];
    char mBaseball[27];
    char mCommonStream[27];
};

// The file of one of the umpire banks.
struct UmpireBankPath
{
    char mPath[27];
};

// One tuned volume: the function that sets it in the sound library, and its volume group.
struct VolumeInfo
{
    Csis::Result (*mpSet)(int value);
    int mGroup;
};

// The functions of one sound event.
struct SoundEventFunctions
{
    void* (*mpStart)(int* parms);
    void (*mpUpdate)(void* instance, int* parms);
    int (*mpStop)(void** instance, int force);
};

extern const SoundBankInfo gSoundBankInfo[NUM_SOUND_BANKS];
extern const AudioModeInfo gAudioModeInfo[NUM_AUDIO_MODES];
extern const SoundInfo gSoundInfo[NUM_SOUNDS];
extern const VolumeInfo gVolumeInfo[NUM_SOUND_VOLUMES];
extern const SoundEventFunctions gSoundEventFunctions[SOUND_FRONTEND_FIRST];
extern const CrowdBankPaths gCrowdBankPaths[NUM_CROWD_LEVELS];
extern const UmpireBankPath gUmpireBankPaths[3];

extern SoundBankManager* gSoundBankManager;

// Set by the audio debug menu, which names them.
extern bool gShowTimerTicks;
extern int gCrowdAttendanceLevel;
extern bool gEnableCrowd;
extern bool gEnableUmp;
extern bool gEnableHeckles;
extern bool gEnableVendors;
extern bool gEnableBatterDitty;

// Any other number counts as a failure.
static inline int ToAudioState(int state)
{
    switch (state) {
    case AUDIO_STATE_OFF:
        return AUDIO_STATE_OFF;
    case AUDIO_STATE_PARTIAL:
        return AUDIO_STATE_PARTIAL;
    case AUDIO_STATE_LOADED:
        return AUDIO_STATE_LOADED;
    case AUDIO_STATE_NONE:
        return AUDIO_STATE_NONE;
    case AUDIO_STATE_FAILED:
        return AUDIO_STATE_FAILED;
    default:
        return AUDIO_STATE_FAILED;
    }
}

// The same again, in the order that EnterMode reports.
static inline int ToReportedState(int state)
{
    switch (state) {
    case AUDIO_STATE_OFF:
        return AUDIO_STATE_OFF;
    case AUDIO_STATE_NONE:
        return AUDIO_STATE_NONE;
    case AUDIO_STATE_PARTIAL:
        return AUDIO_STATE_PARTIAL;
    case AUDIO_STATE_LOADED:
        return AUDIO_STATE_LOADED;
    case AUDIO_STATE_FAILED:
        return AUDIO_STATE_FAILED;
    default:
        return AUDIO_STATE_FAILED;
    }
}

#endif
