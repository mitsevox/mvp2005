// The sound banks: which ones each part of the game keeps in memory, and how a sound in one of them is
// played. The file's name is ours.
#include "unk/soundbank.h"

#include <stdlib.h>

#include "common/assetmanager/assetmanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "snd/cmn/sndevents.h"
#include "unk/tpevents.h"

extern "C" int SNDbankpatpresent(int bhandle, int patnum);

// In progress. Only what the choice of the crowd's sounds reads.
struct BallparkInfo
{
    char mPad00[0x10];
    float mAttendance; // The part of the ballpark that is full.
    char mPad14[0x28];
    int mCapacity;
};

struct BallparkState
{
    char mPad00[0xC];
    BallparkInfo* mpBallpark;
};

struct BallparkOwner
{
    int mUnk0;
    BallparkState* mpState;
};
extern BallparkOwner* lbl_806192E0;

// The sound events that are playing. A new one takes the first slot whose event has ended.
struct SoundEventRing
{
    enum
    {
        NUM_ENTRIES = 64
    };

    struct Entry
    {
        int mSound;
        void* mpInstance;
    };

    SoundEventRing()
    {
        for (int i = 0; i < NUM_ENTRIES; i++) {
            mEntries[i].mpInstance = 0;
        }
        mNext = 0;
    }

    int Start(int sound, int parm1, int parm2, int parm3, int parm4)
    {
        int parms[4];
        parms[0] = parm1;
        parms[1] = parm2;
        parms[2] = parm3;
        parms[3] = parm4;
        int i = 0;
        while (mEntries[i].mpInstance
               && !gSoundEventFunctions[mEntries[i].mSound].mpStop(&mEntries[i].mpInstance, 0)) {
            i++;
            if (i == NUM_ENTRIES) {
                return -1;
            }
        }
        mEntries[i].mSound = sound;
        mEntries[i].mpInstance = gSoundEventFunctions[sound].mpStart(parms);
        mNext = (i + 1) % NUM_ENTRIES;
        return i;
    }

    Entry mEntries[NUM_ENTRIES];
    int mNext; // Set but never read.
};

extern SoundEventRing* gSoundEvents;
extern void* gNewBankHeader;

// Every tuned volume, in the order of cSndMixer's. One without a function is not a sound event's.
const VolumeInfo gVolumeInfo[NUM_SOUND_VOLUMES] = {
    {Set_gHeckle_Vol, VOLUME_GROUP_CROWD},
    {Set_gVendor_Vol, VOLUME_GROUP_CROWD},
    {Set_gBatterDitty_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gPitcher_throw_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBackcatcher_catch_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBall_hit_wall_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBat_hit_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBat_swing_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gHelmetHit_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gFoulPole_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gScoreBar_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gScorebarappear_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gRoundPassed_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gWoodImpact_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gMetalImpact_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gChainlinkfence_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gNumbersup_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gNumbersdown_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gNumbersred_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gTrampolineImpact_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gLawnmower1_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gLawnmower2_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gLawnmower3_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gRewardSfx_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gAmbience_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gRandomAmb_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBallHitGround_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gFoulPole_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gFoulWall_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gPitchCount_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gZone_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gFoulBall_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gRoundFailed_Vol, VOLUME_GROUP_SOUNDS},
    {0, VOLUME_GROUP_MUSIC},
    {Set_gGridHit_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBlocks1move_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBlocks2move_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gWrongPitch_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gMissGrid_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gCheckpoint_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gCrwdAmbPtchMINI_Vol, VOLUME_GROUP_CROWD},
    {Set_gLowscoreIN_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gHiscore_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gRandomPen_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gTimerfive_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gTimer_Vol, VOLUME_GROUP_SOUNDS},
    {0, VOLUME_GROUP_MUSIC},
    {Set_gReg_catch_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gReg_throw_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gPitchWhoosh_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBat_bunt_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gSlide_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBall_bounce_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gHit_by_pitch_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gCollision_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBat_drop_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gBat_break_Vol, VOLUME_GROUP_SOUNDS},
    {Set_gUmpire_Vol, VOLUME_GROUP_SOUNDS},
    {0, VOLUME_GROUP_SOUNDS},
    {Set_gCRWD_ram_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_lowstream_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_histream_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_reacts_gen_Vol, VOLUME_GROUP_CROWD},
    {Set_gIntro_inningtrans_crowd_Vol, VOLUME_GROUP_CROWD},
    {Set_gTension_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheer_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheerApls_Vol, VOLUME_GROUP_CROWD},
    {Set_gAplsFOLLOWCHEER_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheerapplsSHORT_Vol, VOLUME_GROUP_CROWD},
    {Set_gApplsSHORTFOLLOWcheer_Vol, VOLUME_GROUP_CROWD},
    {Set_gBoo_Vol, VOLUME_GROUP_CROWD},
    {Set_gOh_Vol, VOLUME_GROUP_CROWD},
    {Set_gOhBoo_Vol, VOLUME_GROUP_CROWD},
    {Set_gBooFOLLOWOH_Vol, VOLUME_GROUP_CROWD},
    {Set_gOhCheer_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheerFOLLOWOH_Vol, VOLUME_GROUP_CROWD},
    {Set_gOhApplause_Vol, VOLUME_GROUP_CROWD},
    {Set_gAplsFOLLOWOH_Vol, VOLUME_GROUP_CROWD},
    {Set_gApplause_Vol, VOLUME_GROUP_CROWD},
    {Set_gAnticipation_Vol, VOLUME_GROUP_CROWD},
    {Set_gFull_Count_Vol, VOLUME_GROUP_CROWD},
    {0, VOLUME_GROUP_FRONTEND},
    {0, VOLUME_GROUP_MUSIC},
    {Set_gUmpire_Vol, VOLUME_GROUP_FRONTEND},
    {Set_gBat_bunt_Vol, VOLUME_GROUP_FRONTEND},
    {Set_gBat_hit_Vol, VOLUME_GROUP_FRONTEND},
    {Set_gBackcatcher_catch_Vol, VOLUME_GROUP_FRONTEND},
    {Set_gSlide_Vol, VOLUME_GROUP_FRONTEND},
    {Set_gCRWD_ram_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_lowstream_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_histream_Vol, VOLUME_GROUP_CROWD},
    {Set_gCRWD_reacts_gen_Vol, VOLUME_GROUP_CROWD},
    {Set_gIntro_inningtrans_crowd_Vol, VOLUME_GROUP_CROWD},
    {Set_gTension_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheer_Vol, VOLUME_GROUP_CROWD},
    {Set_gCheerApls_Vol, VOLUME_GROUP_CROWD},
    {Set_gAplsFOLLOWCHEER_Vol, VOLUME_GROUP_CROWD},
    {Set_gBoo_Vol, VOLUME_GROUP_CROWD},
    {Set_gOh_Vol, VOLUME_GROUP_CROWD},
};

// An empty bank: no file, no handle, no mode using it.
SoundBank::SoundBank()
{
    mpHeader = 0;
    mHandle = -1;
    mLoaded = false;
    mType = TYPE_NONE;
    mpPath = 0;
    mFileSize = -1;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mUsedByMode[i] = false;
    }
}

// A bank that is still loaded is taken from the sound library first.
SoundBank::~SoundBank()
{
    if (IsLoaded() == true) {
        Unload();
    }
}

// Reads the file into sound memory and hands it to the sound library.
bool SoundBank::Load(const char* path, int type, const char* streamPath, int streamOffset)
{
    void* file = 0;
    int length = 0;
    bool ok = true;
    mType = type;
    if (!ResourceFileExists(path, 0)) {
        ok = false;
    }
    if (ok == true) {
        mFileSize = GetResourceFileSize(path);
        if (streamPath) {
            ok = false;
            if (ResourceFileExists(streamPath, 0)) {
                ok = true;
            }
        }
        if (ok == true) {
            file = fn_802B9300(path, 0x400, 14, &length);
            if (length <= 0 || !file) {
                ok = false;
            }
            if (ok == true) {
                switch (type) {
                case TYPE_SND:
                    ok = AddSndBank(&file, path);
                    break;
                case TYPE_AEMS:
                    ok = AddAemsBank(&file, path, streamPath, streamOffset);
                    break;
                default:
                    ok = false;
                    break;
                }
            }
        }
    }
    mLoaded = ok;
    if (!ok) {
        if (file) {
            MEM_free(file);
        }
        mpHeader = 0;
        mHandle = -1;
    } else {
        mpPath = path;
    }
    return mLoaded;
}

// Takes the bank from the sound library and makes it empty again.
void SoundBank::Unload()
{
    if (IsLoaded() == true) {
        switch (mType) {
        case TYPE_SND:
            SNDbankremove(mHandle);
            if (mpHeader) {
                delete[] (char*)mpHeader;
            }
            break;
        case TYPE_AEMS:
            SNDAEMS_removemodulebank(mHandle);
            if (mpHeader) {
                delete[] (char*)mpHeader;
            }
            break;
        }
    }
    mHandle = -1;
    mpHeader = 0;
    mLoaded = false;
    mpPath = 0;
    mType = TYPE_NONE;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mUsedByMode[i] = false;
    }
}

// The library calls this for the part of an AEMS bank it wants to keep, so the file can be freed.
void* SoundBank::AllocHeader(void* bank, int size, int flags)
{
    gNewBankHeader = new ((cMemHeap*)0x400) char[size];
    return gNewBankHeader;
}

// A bank can report that it needs only its header from now on (7); then the rest of the file is freed.
bool SoundBank::AddSndBank(void** file, const char* path)
{
    bool ok = true;
    int result = SNDbankadd(&mHandle, *file);
    if (result < 0) {
        ok = false;
    } else if (result == 7) {
        mpHeader = new ((cMemHeap*)0x400) char[SNDbankheadersize(mHandle)];
        if (!mpHeader) {
            ok = false;
        } else if (SNDbankheadercopy(mpHeader, mHandle) < 0) {
            ok = false;
            delete[] (char*)mpHeader;
        } else {
            MEM_free(*file);
            *file = 0;
        }
    } else {
        mpHeader = *file;
    }
    return ok;
}

// An AEMS bank needs the events of TPEVENTS.CSI to be there first.
bool SoundBank::AddAemsBank(void** file, const char* path, const char* streamPath, int streamOffset)
{
    bool ok = true;
    if (SoundBankManager::Get()->AreInterfacesRegistered() == true) {
        mpHeader = *file;
        mHandle = SNDAEMS_addmodulebank(*file, (char*)streamPath, streamOffset, AllocHeader);
        if (mHandle >= 0) {
            if (gNewBankHeader) {
                mpHeader = gNewBankHeader;
                gNewBankHeader = 0;
                MEM_free(*file);
                *file = 0;
            }
        } else {
            ok = false;
        }
    } else {
        ok = false;
    }
    return ok;
}

// Nothing is loaded yet, and every volume starts halfway up.
SoundBankManager::SoundBankManager()
{
    mEnabled = false;
    mpInterfaces = 0;
    mpAems1Interfaces = 0;
    mInterfacesRegistered = false;
    mState = AUDIO_STATE_NONE;
    mCommonCrowdLevel = CROWD_LEVEL_NONE;
    mBaseballCrowdLevel = CROWD_LEVEL_NONE;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mModeStates[i] = AUDIO_STATE_NONE;
    }
    for (int i = 0; i < NUM_SOUND_VOLUMES; i++) {
        mVolumes[i] = 63;
    }
    gSoundEvents = new ((cMemHeap*)0) SoundEventRing;
}

// The first caller creates the manager.
SoundBankManager* SoundBankManager::Get()
{
    if (!gSoundBankManager) {
        gSoundBankManager = new ((cMemHeap*)0) SoundBankManager;
    }
    return gSoundBankManager;
}

// Each bank unloads itself as it is destroyed.
SoundBankManager::~SoundBankManager()
{
}

// The banks that no mode unloads.
void SoundBankManager::LoadPermanentBanks()
{
    if (mEnabled == true) {
        if (!mInterfacesRegistered) {
            RegisterInterfaces();
        }
        LoadBankForCrowd(bnk_common_sfx, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_bat_ditty, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_heckle_a, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_heckle_b, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_heckle_c, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_heckle_d, CROWD_LEVEL_NONE);
        LoadBankForCrowd(bank_heckle_e, CROWD_LEVEL_NONE);
    }
}

// Leaves every mode, then takes the list of sound events from the library.
void SoundBankManager::Destroy()
{
    if (IsReady() == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            LeaveMode(i);
        }
    }
    if (mInterfacesRegistered == true) {
        Snd::Aems::RemoveAems1CompatibilitySystem();
        MEM_free(mpAems1Interfaces);
        Csis::System::Unsubscribe(mpInterfaces);
        MEM_free(mpInterfaces);
        mInterfacesRegistered = false;
    }
    if (gSoundBankManager) {
        delete gSoundBankManager;
        gSoundBankManager = 0;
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

// The levels go by the number of people, not by how full the ballpark is.
static inline CrowdLevel GetCrowdLevel(float attendance, float capacity)
{
    float people = attendance * capacity;
    CrowdLevel level = CROWD_LEVEL_NONE;
    if (people >= 0.0f) {
        if (people < 12000.0f) {
            level = CROWD_LEVEL_QUARTER;
        } else if (people < 24000.0f) {
            level = CROWD_LEVEL_HALF;
        } else if (people < 36000.0f) {
            level = CROWD_LEVEL_3_QUARTERS;
        } else {
            level = CROWD_LEVEL_FULL;
        }
    }
    return level;
}

// Also puts back the banks of the other modes in use, where this mode took them away.
int SoundBankManager::EnterMode(int mode)
{
    if (!mEnabled) {
        mModeStates[mode] = AUDIO_STATE_OFF;
    } else if (mModeStates[mode] < AUDIO_STATE_PARTIAL) {
        if (!mInterfacesRegistered) {
            RegisterInterfaces();
        }
        UnloadModeBanks(mode);
        BallparkState* state = lbl_806192E0->mpState;
        if (mode == AUDIOMODE_FE) {
            gCrowdAttendanceLevel = CROWD_LEVEL_FULL;
        } else if (state) {
            gCrowdAttendanceLevel = GetCrowdLevel(state->mpBallpark->mAttendance, state->mpBallpark->mCapacity);
        }
        mModeStates[mode] = ToAudioState(LoadModeBanks(mode));
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (i != mode && mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                LoadModeBanks(i);
            }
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

// Unloads the banks that can't stay while the mode is in use.
void SoundBankManager::UnloadModeBanks(int mode)
{
    for (int i = 0; i < NUM_SOUND_BANKS; i++) {
        if (gSoundBankInfo[i].mNotInMode[mode] == true) {
            UnloadBank(i);
        }
    }
}

// Forgets the crowd level along with a crowd bank.
void SoundBankManager::UnloadBank(int bank)
{
    if (mBanks[bank].IsLoaded() == true) {
        mBanks[bank].Unload();
    }
    if (bank == bnk_common_crowd) {
        mCommonCrowdLevel = CROWD_LEVEL_NONE;
    } else if (bank == bank_baseball_crowd) {
        mBaseballCrowdLevel = CROWD_LEVEL_NONE;
    }
}

// Loads the banks a mode uses. Where one can't be loaded, its alternate stands in for it.
int SoundBankManager::LoadModeBanks(int mode)
{
    bool loaded = false;
    bool failed = false;
    for (int i = 0; i < NUM_SOUND_BANKS; i++) {
        if (gAudioModeInfo[mode].mBanks[i] == true) {
            if (LoadBank(i) == true) {
                loaded = true;
                mBanks[i].SetUsedByMode(mode, true);
            } else {
                int alternate = gSoundBankInfo[i].mAlternate;
                if (alternate != -1) {
                    if (LoadBank(alternate) == true) {
                        loaded = true;
                        mBanks[alternate].SetUsedByMode(mode, true);
                    } else {
                        failed = true;
                    }
                } else {
                    failed = true;
                }
            }
        }
    }
    if (!loaded && failed == true) {
        return AUDIO_STATE_FAILED;
    }
    return failed ? AUDIO_STATE_PARTIAL : AUDIO_STATE_LOADED;
}

// The two crowd banks are for the same crowd level, so a new level for one also reloads the other.
void SoundBankManager::LoadBankForCrowd(int bank, int crowdLevel)
{
    if (bank == bnk_common_crowd || bank == bank_baseball_crowd) {
        gCrowdAttendanceLevel = crowdLevel;
    }
    LoadBank(bank);
    if (bank == bnk_common_crowd) {
        if (mBanks[bank_baseball_crowd].IsLoaded() == true && mBaseballCrowdLevel != gCrowdAttendanceLevel) {
            UnloadBank(bank_baseball_crowd);
            LoadBank(bank_baseball_crowd);
        }
    } else if (bank == bank_baseball_crowd) {
        if (mBanks[bnk_common_crowd].IsLoaded() == true && mCommonCrowdLevel != gCrowdAttendanceLevel) {
            UnloadBank(bnk_common_crowd);
            LoadBank(bnk_common_crowd);
        }
    }
}

// A bank is not loaded while a mode that can't have it is in use. The umpire's voice is picked at
// random.
bool SoundBankManager::LoadBank(int bank)
{
    bool result = true;
    bool alreadyLoaded = false;
    if (mBanks[bank].IsLoaded() == true) {
        if ((bank == bnk_common_crowd && mCommonCrowdLevel != gCrowdAttendanceLevel)
            || (bank == bank_baseball_crowd && mBaseballCrowdLevel != gCrowdAttendanceLevel)) {
            UnloadBank(bank);
        } else {
            alreadyLoaded = true;
        }
    }
    if (!alreadyLoaded) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL && gSoundBankInfo[bank].mNotInMode[i] == true) {
                result = false;
                break;
            }
        }
        if (result == true) {
            const char* path;
            const char* streamPath = 0;
            switch (bank) {
            case bnk_common_crowd:
                path = gCrowdBankPaths[gCrowdAttendanceLevel].mCommon;
                streamPath = gCrowdBankPaths[gCrowdAttendanceLevel].mCommonStream;
                break;
            case bank_baseball_crowd:
                path = gCrowdBankPaths[gCrowdAttendanceLevel].mBaseball;
                break;
            case bank_ump:
                path = gUmpireBankPaths[rand() % 3].mPath;
                break;
            default:
                path = gSoundBankInfo[bank].mPath;
                if (gSoundBankInfo[bank].mStreams == true) {
                    streamPath = gSoundBankInfo[bank].mStreamPath;
                }
                break;
            }
            result = mBanks[bank].Load(path, gSoundBankInfo[bank].mType, streamPath, gSoundBankInfo[bank].mStreamOffset);
            if (result) {
                if (bank == bnk_common_crowd) {
                    mCommonCrowdLevel = gCrowdAttendanceLevel;
                } else if (bank == bank_baseball_crowd) {
                    mBaseballCrowdLevel = gCrowdAttendanceLevel;
                }
            }
        }
    }
    return result;
}

// Unloads the banks that no other mode in use needs. The crowd banks always go, so that the next mode
// can choose their crowd level. Every sound event stops.
void SoundBankManager::LeaveMode(int mode)
{
    if (mEnabled == true && mModeStates[mode] >= AUDIO_STATE_PARTIAL) {
        int i;
        int j;
        for (i = 0; i < NUM_SOUND_BANKS; i++) {
            if (mBanks[i].IsLoaded() == true && mBanks[i].IsUsedByMode(mode) == true) {
                mBanks[i].SetUsedByMode(mode, false);
                bool needed = false;
                if (i != bnk_common_crowd && i != bank_baseball_crowd) {
                    for (j = 0; j < NUM_AUDIO_MODES; j++) {
                        if (j != mode && mModeStates[j] >= AUDIO_STATE_PARTIAL && mBanks[i].IsUsedByMode(j) == true
                            && gAudioModeInfo[j].mBanks[i] == true) {
                            needed = true;
                            break;
                        }
                    }
                }
                if (!needed) {
                    UnloadBank(i);
                }
            }
        }
        mModeStates[mode] = AUDIO_STATE_NONE;
        mState = AUDIO_STATE_NONE;
        for (j = 0; j < NUM_AUDIO_MODES; j++) {
            if (j != mode && mModeStates[j] >= AUDIO_STATE_PARTIAL) {
                LoadModeBanks(j);
                mState = mModeStates[j];
            }
        }
        SoundEventRing* ring = gSoundEvents;
        for (i = 0; i < SoundEventRing::NUM_ENTRIES; i++) {
            if (ring->mEntries[i].mpInstance) {
                gSoundEventFunctions[ring->mEntries[i].mSound].mpStop(&ring->mEntries[i].mpInstance, 1);
            }
        }
    }
}

// Returns the sound's handle, or its slot in gSoundEvents if it is an event.
int SoundBankManager::Play(int sound, int parm1, int parm2, int parm3, int parm4)
{
    int result = -1;
    if (IsReady() == true && sound >= 0 && sound < NUM_SOUNDS) {
        switch (gSoundBankInfo[gSoundInfo[sound].mBank].mType) {
        case SoundBank::TYPE_SND:
            result = PlaySndBankSound(sound);
            break;
        case SoundBank::TYPE_AEMS:
            result = StartEvent(sound, parm1, parm2, parm3, parm4);
            break;
        }
    }
    return result;
}

// Plays a patch of a plain bank, or the matching patch of its alternate.
int SoundBankManager::PlaySndBankSound(int sound)
{
    int result = -1;
    int bank = gSoundInfo[sound].mBank;
    int handle = GetBankHandle(bank);
    int patch = gSoundInfo[sound].mPatch;
    if (handle < 0) {
        handle = GetBankHandle(gSoundBankInfo[bank].mAlternate);
        patch = gSoundInfo[sound].mAlternatePatch;
    }
    if (handle >= 0) {
        SetPlayOptions(sound);
        if (SNDbankpatpresent(handle, patch)) {
            SNDSYS_entercritical();
            result = SNDBANK_play(handle, patch, &mPlayOptions);
            SNDSYS_leavecritical();
        }
    }
    return result;
}

// Returns the library's handle for the bank, or -1 while it is not loaded.
int SoundBankManager::GetBankHandle(int bank)
{
    int handle = -1;
    if (IsReady() == true && bank >= 0 && bank < NUM_SOUND_BANKS && mBanks[bank].IsLoaded() == true) {
        handle = mBanks[bank].GetHandle();
    }
    return handle;
}

// Plain sounds play from straight ahead at middle C, with their tuned volume.
void SoundBankManager::SetPlayOptions(int sound)
{
    SNDplaysetdef(&mPlayOptions);
    mPlayOptions.fxlevel0 = 0;
    if (gSoundInfo[sound].mVolume > -1) {
        mPlayOptions.vol = mVolumes[gSoundInfo[sound].mVolume];
    }
    mPlayOptions.keynum = 60;
    mPlayOptions.velocity = 127;
    mPlayOptions.azimuth = 0;
    mPlayOptions.elevation = 0;
}

// Plain banks take the volume from 0 to 127 when a sound starts; the event system takes it from 0 to
// 0x7FFF at once. The master volume has a function of its own.
void SoundBankManager::SetVolume(int percent, int volume)
{
    int level = percent > 100 ? 100 : (percent < 0 ? 0 : percent);
    if (volume < NUM_SOUND_VOLUMES) {
        mVolumes[volume] = level * 127 / 100;
        if (mInterfacesRegistered == true) {
            level = level * 0x7fff / 100;
            if (gVolumeInfo[volume].mpSet && gVolumeInfo[volume].mpSet != Set_gAEMSmaxVol) {
                gVolumeInfo[volume].mpSet(level);
            }
        }
    }
}

// The debug menu can turn off some kinds of sound.
int SoundBankManager::StartEvent(int sound, int parm1, int parm2, int parm3, int parm4)
{
    int slot = -1;
    int bank = gSoundInfo[sound].mBank;
    if (bank >= 0 && bank < NUM_SOUND_BANKS && mBanks[bank].IsLoaded() == true) {
        bool allowed = true;
        switch (bank) {
        case bank_ump:
            if (!gEnableUmp) {
                allowed = false;
            }
            break;
        case bank_heckle_a:
        case bank_heckle_b:
        case bank_heckle_c:
        case bank_heckle_d:
        case bank_heckle_e:
            if (!gEnableHeckles) {
                allowed = false;
            }
            break;
        case bank_vendor:
        case bank_vndrcbp:
            if (!gEnableVendors) {
                allowed = false;
            }
            break;
        case bank_bat_ditty:
            if (!gEnableBatterDitty) {
                allowed = false;
            }
            break;
        case bank_baseball_crowd:
        case bnk_common_crowd:
            if (!gEnableCrowd) {
                allowed = false;
            }
            break;
        }
        if (allowed) {
            slot = gSoundEvents->Start(sound, parm1, parm2, parm3, parm4);
        }
    }
    return slot;
}

// Gives a playing event new parameters, if the slot still holds the same sound.
void SoundBankManager::UpdateEvent(int sound, int slot, int parm1, int parm2, int parm3, int parm4)
{
    if (IsReady() == true && slot >= 0) {
        int parms[4];
        parms[0] = parm1;
        parms[1] = parm2;
        parms[2] = parm3;
        parms[3] = parm4;
        if (gSoundEvents->mEntries[slot].mSound == sound && gSoundEvents->mEntries[slot].mpInstance) {
            gSoundEventFunctions[sound].mpUpdate(gSoundEvents->mEntries[slot].mpInstance, parms);
        }
    }
}

// Stops a playing event, if the slot still holds the same sound.
void SoundBankManager::StopEvent(int sound, int slot)
{
    if (IsReady() == true && slot >= 0) {
        SoundEventRing* ring = gSoundEvents;
        if (ring->mEntries[slot].mSound == sound && ring->mEntries[slot].mpInstance) {
            gSoundEventFunctions[sound].mpStop(&ring->mEntries[slot].mpInstance, 1);
            ring->mEntries[slot].mpInstance = 0;
        }
    }
}

// Loads the list of sound events and finds them all.
void SoundBankManager::RegisterInterfaces()
{
    int interfacesLength = 0;
    int aems1Length = 0;
    if (!mInterfacesRegistered && ResourceFileExists("AUDIO/AEMS/TPEVENTS.CSI", 0)
        && ResourceFileExists("AUDIO/AEMS/TPEVENTS.A1C", 0)) {
        mpInterfaces = fn_802B9300("AUDIO/AEMS/TPEVENTS.CSI", 0x400, 14, &interfacesLength);
        mpAems1Interfaces = fn_802B9300("AUDIO/AEMS/TPEVENTS.A1C", 0x400, 14, &aems1Length);
        if (mpInterfaces && interfacesLength > 0 && mpAems1Interfaces && aems1Length > 0) {
            if (Csis::System::Subscribe(mpInterfaces) >= 0
                && Snd::Aems::AddAems1CompatibilitySystem(mpAems1Interfaces) >= 0) {
                FindTpeventsHandles();
                mInterfacesRegistered = true;
            }
        }
    }
}

// The game also has a master volume of its own. It follows unless a baseball game and the ballpark
// editor are both in use.
void SoundBankManager::SetMasterVolume(int percent)
{
    int level = percent > 100 ? 100 : (percent < 0 ? 0 : percent);
    level = level * 0x7fff / 100;
    Set_gAEMSmaxVol(level);
    if (mModeStates[AUDIOMODE_BASEBALL] < AUDIO_STATE_PARTIAL
        || mModeStates[AUDIOMODE_CREATE_BALLPARK] < AUDIO_STATE_PARTIAL) {
        Set_gMasterVol(level);
    }
}

// The banks that belong to a menu or a ballpark.
void SoundBankManager::UnloadGameBanks()
{
    UnloadBank(bank_fe);
    UnloadBank(bank_ump);
    UnloadBank(bank_baseball_sfx);
    UnloadBank(bank_baseball_crowd);
    UnloadBank(bnk_common_crowd);
}
