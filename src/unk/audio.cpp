// The audio system: starts the sound library and tells every part of the audio when the game moves
// from one mode to the next. The file's name is ours.
#include "unk/audio.h"

#include "common/ai/scenes/scene.h"
#include "common/database/databasetablemanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "snd/sndo.h"
#include "unk/native_render_api.h"
#include "unk/speechevents.h"

// In progress. The front end's main object. Only what the volume options read.
class Unk800B64BC : public cAnimClient
{
public:
    Unk800B64BC();

    static Unk800B64BC* Get();

    char mPad24[0x94];
    int mUnkB8; // Not zero: the volumes are in the options of the first scene, not the saved ones.
    char mPadBC[0x1C];
};
extern Unk800B64BC* lbl_8061A32C;

inline Unk800B64BC* Unk800B64BC::Get()
{
    if (!lbl_8061A32C) {
        lbl_8061A32C = new ((cMemHeap*)0) Unk800B64BC;
    }
    return lbl_8061A32C;
}

// Finds one of the first three scenes in the pool.
cScene* GetSceneAt(unsigned int slot);

// Draws text on the screen, while debug text is switched on.
void PrintDebugText(float x, float y, const char* format, ...);
extern "C" unsigned int TIMER_getticks();
extern "C" int SNDSYS_vectortoreal();

// Gives the speech library memory from the sound event system's heap.
void* AllocCsis(int size)
{
    cMVPCsisAllocator* allocator = cMVPCsisAllocator::Get();
    if (allocator) {
        return allocator->Alloc(size, NULLALLOCTVP);
    }
    return 0;
}

// Frees memory from the same heap.
void FreeCsis(void* block)
{
    cMVPCsisAllocator* allocator = cMVPCsisAllocator::Get();
    if (allocator) {
        allocator->Free(block, 0);
    }
}

void* cMVPCsisAllocator::Alloc(size_t size, const EA::TagValuePair& flags)
{
    return new ((cMemHeap*)mMemoryClass) char[size];
}

// The memory class finds the size itself.
void cMVPCsisAllocator::Free(void* block, size_t size)
{
    if (block) {
        delete[] (char*)block;
    }
}

// Only the audio system holds the allocator, so it does not count its users.
int cMVPCsisAllocator::AddRef()
{
    return 0;
}

int cMVPCsisAllocator::Release()
{
    return 0;
}

// The heap is a memory class of its own, inside one block of the main heap.
cMVPCsisAllocator::cMVPCsisAllocator()
{
    mpPool = new ((cMemHeap*)0) char[0x6400];
    mMemoryClass = MEMCLASS_findunused();
    MEMCLASS_create(mMemoryClass, "cMVPCsisAllocator", mpPool, 0x6400, 4, 4, 0, 0, 0, 1);
}

cMVPCsisAllocator::~cMVPCsisAllocator()
{
    MEMCLASS_remove(mMemoryClass);
    if (mpPool) {
        delete[] (char*)mpPool;
    }
    gCsisAllocator = 0;
}

cMVPCsisAllocator* cMVPCsisAllocator::Get()
{
    if (!gCsisAllocator) {
        gCsisAllocator = new ((cMemHeap*)0) cMVPCsisAllocator;
    }
    return gCsisAllocator;
}

void cMVPCsisAllocator::Destroy()
{
    if (gCsisAllocator) {
        delete gCsisAllocator;
    }
}

void FrontendAudio::Create()
{
    gFrontendAudio = new ((cMemHeap*)0) FrontendAudio;
}

FrontendAudio* FrontendAudio::Get()
{
    return gFrontendAudio;
}

void FrontendAudio::Destroy()
{
    if (gFrontendAudio) {
        delete gFrontendAudio;
    }
}

// Everything starts switched on.
FrontendAudio::FrontendAudio()
{
    mReactionDelay = -1;
    mMusicOff = false;
    mSoundOff = false;
    mReactionKind = 0;
    gFrontendAudio = this;
    mpMixer = cSndMixer::Find(gMixerNameHash);
    mMusicOff = false;
    mSoundOff = false;
}

void FrontendAudio::EnterFrontend()
{
    AudioSystem::Get()->EnterMode(AUDIOMODE_FE);
}

void FrontendAudio::LeaveFrontend()
{
    AudioSystem::Get()->LeaveMode(AUDIOMODE_FE);
}

void FrontendAudio::Update()
{
    if (mReactionDelay >= 0) {
        mReactionDelay--;
    }
}

FrontendAudio::~FrontendAudio()
{
    gFrontendAudio = 0;
    AudioSystem::Get()->LeaveMode(AUDIOMODE_FE);
}

// The numbers from 0xA4 on stand for sounds of the ballpark, and for starting and stopping the songs.
void FrontendAudio::Play(int sound)
{
    if (sound >= SOUND_FRONTEND_FIRST && sound < NUM_SOUNDS) {
        switch (sound) {
        case 0xB1:
            if (!mMusicOff) {
                SongPlayer::Get()->Play(0);
            }
            break;
        case 0xB2:
            if (!mMusicOff) {
                SongPlayer::Get()->Stop(0);
            }
            break;
        case 0xA4:
            SoundBankManager::Get()->Play(SOUND_Umpire, 2, 1, 10, 0);
            break;
        case 0xA5:
            SoundBankManager::Get()->Play(SOUND_Umpire, 2, 1, 12, 0);
            break;
        case 0xA6:
            SoundBankManager::Get()->Play(SOUND_Umpire, 2, 1, 12, 0);
            break;
        case 0xA7:
            SoundBankManager::Get()->Play(SOUND_Umpire, 2, 1, 11, 0);
            break;
        case 0xA8:
            SoundBankManager::Get()->Play(SOUND_Umpire, 2, 1, 4, 0);
            break;
        case 0xA9:
            if (Commentary::Get()->IsReady() && Commentary::Get()->HasUnk74()) {
                Speech_Unk808A();
            }
            break;
        case 0xAA:
            if (Commentary::Get()->IsReady() && Commentary::Get()->HasUnk74()) {
                Speech_Unk808A();
            }
            break;
        case 0xAB:
            SoundBankManager::Get()->Play(SOUND_bat_bunt, 2, 1, 70, 0);
            break;
        case 0xAC:
            SoundBankManager::Get()->Play(SOUND_bat_hit, 2, 1, 70, 0);
            break;
        case 0xAD:
            SoundBankManager::Get()->Play(SOUND_bat_hit, 2, 1, 90, 0);
            break;
        case 0xAE:
            SoundBankManager::Get()->Play(SOUND_bat_hit, 2, 1, 140, 0);
            break;
        case 0xAF:
            SoundBankManager::Get()->Play(SOUND_backcatcher_catch_pitch, 2, 1, 90, 0);
            break;
        case 0xB0:
            SoundBankManager::Get()->Play(SOUND_slide, 100, 1, 0, 0);
            break;
        case 0xB3:
        case 0xB4:
            break;
        default:
            if (!mSoundOff) {
                SoundBankManager::Get()->Play(sound, 0, 0, 0, 0);
            }
            break;
        }
    }
}

float FrontendAudio::GetGroupVolume(int group)
{
    return gGroupVolumes[group];
}

// Saving puts the volume in the options of the game being played, or else in the saved ones.
void FrontendAudio::SetGroupVolume(int group, float volume, bool save)
{
    if (GetGroupVolume(group) != volume) {
        gFrontendAudio->mpMixer->SetGroupVolume(group, volume);
        if (save) {
            if (Unk800B64BC::Get()->mUnkB8) {
                GetSceneAt(0)->mUnk6F8->mGameOptions->SetVolume(group, volume);
            } else {
                lbl_8061930C->GetSavedGameOptions()->SetVolume(group, volume);
            }
        }
    }
}

// The caller passes how full the ballpark is, but the crowd does not use it.
void FrontendAudio::StartCrowd(float attendance)
{
    CrowdSounds::Get();
    if (gCrowdSoundsReady) {
        CrowdSounds::Get()->StartNoise(AUDIOMODE_FE);
    }
}

void FrontendAudio::StopCrowd()
{
    CrowdSounds::Get()->StopNoise(true);
}

// The crowd cheers, cheers and claps, sighs or boos. Unless it is forced, it does not cheer twice or
// complain twice in a short time.
void FrontendAudio::PlayCrowdReaction(int reaction, int parm, int force)
{
    if (mReactionDelay >= 0 && force != 1 && gCrowdReactionKinds[reaction] == mReactionKind) {
        return;
    }
    mReactionDelay = 90;
    mReactionKind = gCrowdReactionKinds[reaction];
    switch (reaction) {
    case 0:
        SoundBankManager::Get()->Play(SOUND_cheer, parm, 0, 0, 0);
        break;
    case 1:
        SoundBankManager::Get()->Play(SOUND_cheerapls, parm, 0, 0, 0);
        break;
    case 2:
        SoundBankManager::Get()->Play(SOUND_oh, parm, 0, 0, 0);
        break;
    case 3:
        SoundBankManager::Get()->Play(SOUND_boo, parm, 0, 0, 0);
        break;
    }
}

// Each bit of the mask allows one song.
void FrontendAudio::SetSongs(int mask)
{
    for (int i = 0; i < 9; i++) {
        SongPlayer::Get()->SetSongOn(i, (mask >> i) & 1 ? true : false);
    }
}

void FrontendAudio::SetCrowdIntensity(float intensity)
{
    CrowdSounds::Get()->SetIntensity(intensity, true);
}

AudioSystem::AudioSystem() : cAnimClient(0x12, 0)
{
    mEnabled = false;
    mInitialized = false;
    mpHeap = 0;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mModes[i].mState = AUDIO_STATE_NONE;
        mModes[i].mUsers = 0;
    }
}

AudioSystem* AudioSystem::Get()
{
    if (!gAudioSystem) {
        gAudioSystem = new ((cMemHeap*)0) AudioSystem;
    }
    return gAudioSystem;
}

AudioSystem::~AudioSystem()
{
}

// The modes that are still in use are left first, however many users they have.
void AudioSystem::Destroy()
{
    if (mEnabled == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModes[i].mUsers) {
                mModes[i].mUsers = 1;
                LeaveMode(i);
            }
        }
        GameSounds::Get()->Destroy();
        SongPlayer::Get()->Destroy();
        Commentary::Get()->Destroy();
        CrowdSounds::Get()->Destroy();
        StreamPlayer::Get()->Stop();
        SoundBankManager::Get()->Destroy();
        Snd::System::Restore();
        Csis::System::Restore();
        StreamPlayer::Get()->Destroy();
        if (mpHeap) {
            delete[] (char*)mpHeap;
            mpHeap = 0;
        }
        cMVPCsisAllocator::Get()->Destroy();
    }
    if (gAudioSystem) {
        delete gAudioSystem;
    }
}

void AudioSystem::Enable()
{
    mEnabled = true;
    SoundBankManager::Get()->Enable();
    StreamPlayer::Get()->Enable();
    CrowdSounds::Get()->Enable();
    Commentary::Get()->Enable();
    SongPlayer::Get()->Enable();
    GameSounds::Get()->Enable();
}

// Runs while the game loads, so it moves the loading bar on twice.
void AudioSystem::Start()
{
    if (mEnabled == true) {
        if (!mInitialized) {
            Init();
        }
        if (mInitialized == true) {
            StreamPlayer::Get()->Start();
            StreamPlayer::Get()->EnterMode(AUDIOMODE_FE);
            SoundBankManager::Get()->LoadPermanentBanks();
            CrowdSounds::Get()->Start();
            lbl_8061FEDC->DrawLoadingProgress(0.058536585f, 2);
            Commentary::Get()->Start();
            SongPlayer::Get()->Start();
            GameSounds::Get()->Start();
            lbl_8061FEDC->DrawLoadingProgress(0.22926827f, 2);
        }
    }
}

// The first user of a mode loads what it needs; the others only count.
int AudioSystem::EnterMode(int mode)
{
    MEM_validateclasses();
    int state = AUDIO_STATE_NONE;
    if (!mEnabled) {
        state = AUDIO_STATE_OFF;
    } else if (!mInitialized) {
        state = AUDIO_STATE_FAILED;
    }
    if (state != AUDIO_STATE_OFF && state != AUDIO_STATE_FAILED) {
        if (mode == AUDIOMODE_BASEBALL || mode == AUDIOMODE_CREATE_BALLPARK) {
            gPlayerNames->Load();
        }
        if (mModes[mode].mUsers) {
            mModes[mode].mUsers++;
            state = ToAudioState(mModes[mode].mState);
        } else {
            gAudioMode = mode;
            if (gAudioModeInfo[mode].mUsesSoundBanks) {
                AddState(&state, SoundBankManager::Get()->EnterMode(mode));
            }
            if (gAudioModeInfo[mode].mUsesStreams) {
                AddState(&state, StreamPlayer::Get()->EnterMode(mode));
            }
            if (gAudioModeInfo[mode].mUsesCrowd) {
                AddState(&state, CrowdSounds::Get()->EnterMode(mode));
            }
            if (gAudioModeInfo[mode].mUsesCommentary) {
                AddState(&state, Commentary::Get()->EnterMode(mode));
            }
            if (gAudioModeInfo[mode].mUsesSongs) {
                AddState(&state, SongPlayer::Get()->EnterMode(mode));
            }
        }
    }
    mModes[mode].mState = ToAudioState(state);
    if (state >= AUDIO_STATE_PARTIAL) {
        mModes[mode].mUsers = 1;
        cSndMixer::Find(gMixerNameHash)->Apply();
    }
    MEM_validateclasses();
    return state;
}

// The last user to leave a mode unloads it.
void AudioSystem::LeaveMode(int mode)
{
    MEM_validateclasses();
    if (mModes[mode].mUsers) {
        if (mode == AUDIOMODE_BASEBALL || mode == AUDIOMODE_CREATE_BALLPARK) {
            gPlayerNames->Unload();
        }
        mModes[mode].mUsers--;
        if (!mModes[mode].mUsers) {
            mModes[mode].mState = AUDIO_STATE_NONE;
            if (gAudioModeInfo[mode].mUsesCommentary) {
                Commentary::Get()->LeaveMode(mode);
            }
            if (gAudioModeInfo[mode].mUsesSongs) {
                SongPlayer::Get()->LeaveMode(mode);
            }
            if (gAudioModeInfo[mode].mUsesCrowd) {
                CrowdSounds::Get()->LeaveMode(mode);
            }
            if (gAudioModeInfo[mode].mUsesSoundBanks) {
                SoundBankManager::Get()->LeaveMode(mode);
            }
            if (gAudioModeInfo[mode].mUsesStreams) {
                StreamPlayer::Get()->LeaveMode(mode);
            }
        }
    }
    MEM_validateclasses();
}

// Runs once a frame. gAudioUpdateDelay holds the audio still for that many frames.
void AudioSystem::ClientSlot5()
{
    if (gAudioUpdateDelay > 0) {
        gAudioUpdateDelay--;
    } else if (mEnabled == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (IsModeReady(i) == true && gAudioModeInfo[i].mUsesCommentary == true) {
                Commentary::Get()->Update(i);
            }
        }
        SongPlayer::Get()->Update();
        StreamPlayer::Get()->Update();
        CrowdSounds::Get()->Update();
        GameSounds::Get()->Update();
    }
}

// For the debug menu's "Show Timer Ticks".
void AudioSystem::ShowTimer()
{
    if (gShowTimerTicks == true) {
        PrintDebugText(0.05f, 0.3f, "Timer Ticks = %d", TIMER_getticks());
    }
}

// Starts the sound library, unless something already has.
bool AudioSystem::Init()
{
    bool ok = true;
    if (!mInitialized) {
        mpHeap = new ((cMemHeap*)0x400) char[0x32000];
        if (!Snd::System::IsInited()) {
            if (!SetUpOutput()) {
                ok = false;
            } else if (SNDSYS_vectortoreal() < 0) {
                ok = false;
            }
            if (ok && Snd::Memory::SetHeap((Snd::Device)0, mpHeap, 0x32000) < 0) {
                ok = false;
            }
            if (ok && Csis::System::SetAllocator(cMVPCsisAllocator::Get()) < 0) {
                ok = false;
            }
            if (ok && Csis::System::Init() < 0) {
                ok = false;
            }
            if (ok && Snd::System::VectorToCsisMutex() < 0) {
                ok = false;
            }
            if (ok && Snd::System::Init(0x90204) < 0) {
                ok = false;
            }
            if (ok) {
                mInitialized = true;
            }
        }
    }
    if (!ok) {
        if (mpHeap) {
            delete[] (char*)mpHeap;
        }
    }
    return mInitialized;
}

// Adds the state of one part to the state of the whole: loaded only while every part is.
void AudioSystem::AddState(int* total, int state)
{
    if (*total == AUDIO_STATE_NONE) {
        *total = state;
    } else if (*total < 0) {
        if (state > 0) {
            *total = AUDIO_STATE_PARTIAL;
        }
    } else if (state <= 0) {
        *total = AUDIO_STATE_PARTIAL;
    }
}

bool AudioSystem::IsModeReady(int mode)
{
    return mEnabled == true && mModes[mode].mUsers && mModes[mode].mState >= AUDIO_STATE_PARTIAL;
}

bool AudioSystem::SetUpOutput()
{
    return SetUpVoices();
}

bool AudioSystem::SetUpVoices()
{
    Snd::System::SetVoices((Snd::Device)0, 32);
    Snd::System::SetCompatibilityLevel((Snd::CompatibilityMode)0);
    Snd::System::SetOutputMode((Snd::OutputMode)8);
    return true;
}

bool AudioSystem::IsEnabled()
{
    return mEnabled;
}
