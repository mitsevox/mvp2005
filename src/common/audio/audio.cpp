// The audio system: starts the sound library and tells every part of the audio when the game moves
// from one mode to the next. The file's name is ours.
#include "common/audio/audio.h"
#include "common/audio/scenesounds.h"
#include "common/audio/sndmixer.h"

#include "common/ai/scenes/scene.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "snd/sndo.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"
#include "common/audio/speechevents.h"

extern "C" int TIMER_getticks();
extern "C" int SNDSYS_vectortoreal();

// Gives the speech library memory from the sound event system's heap.
void* AllocCsis(unsigned int size)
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

// Takes the memory from the allocator's own heap. The flags are not used.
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

// The allocator does not count its users.
int cMVPCsisAllocator::AddRef()
{
    return 0;
}

// Does not free the allocator; only Destroy does.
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

// Gives the heap and its block back.
cMVPCsisAllocator::~cMVPCsisAllocator()
{
    MEMCLASS_remove(mMemoryClass);
    if (mpPool) {
        delete[] (char*)mpPool;
    }
    gCsisAllocator = 0;
}

// The allocator is made the first time something asks for it.
cMVPCsisAllocator* cMVPCsisAllocator::Get()
{
    if (!gCsisAllocator) {
        gCsisAllocator = new ((cMemHeap*)0) cMVPCsisAllocator;
    }
    return gCsisAllocator;
}

// Deletes the allocator, if there is one.
void cMVPCsisAllocator::Destroy()
{
    if (gCsisAllocator) {
        delete gCsisAllocator;
    }
}

// Makes the one object the menus play their sounds through.
void FrontendAudio::Create()
{
    gFrontendAudio = new ((cMemHeap*)0) FrontendAudio;
}

// Returns that object, or 0 before Create.
FrontendAudio* FrontendAudio::Get()
{
    return gFrontendAudio;
}

// Deletes it, which also leaves the menus' audio mode.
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
    mpMixer = cSndMixer::Find(kMixerNameHash);
    mMusicOff = false;
    mSoundOff = false;
}

// Loads what the menus need from the audio.
void FrontendAudio::EnterFrontend()
{
    AudioSystem::Get()->EnterMode(AUDIOMODE_FE);
}

// Unloads it again.
void FrontendAudio::LeaveFrontend()
{
    AudioSystem::Get()->LeaveMode(AUDIOMODE_FE);
}

// Counts down to when the crowd may react in the same way again.
void FrontendAudio::Update()
{
    if (mReactionDelay >= 0) {
        mReactionDelay--;
    }
}

// Leaves the menus' audio mode.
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
                SongPlayer::Get()->Play(SONG_SOURCE_STREAM);
            }
            break;
        case 0xB2:
            if (!mMusicOff) {
                SongPlayer::Get()->Stop(SONG_SOURCE_STREAM);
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
            if (Commentary::Get()->IsReady() && Commentary::Get()->HasRally()) {
                Speech_Unk808A();
            }
            break;
        case 0xAA:
            if (Commentary::Get()->IsReady() && Commentary::Get()->HasRally()) {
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

// The volume the player chose for a group of sounds, from 0 to 1.
float FrontendAudio::GetGroupVolume(int group)
{
    return gGroupVolumes[group];
}

// Saving puts the volume in the options of the game that the menus belong to, or else in the saved ones.
void FrontendAudio::SetGroupVolume(int group, float volume, bool save)
{
    if (GetGroupVolume(group) != volume) {
        gFrontendAudio->mpMixer->SetGroupVolume(group, volume);
        if (save) {
            if (cFEManager::Get()->GetInGame()) {
                GetSceneAt(0)->mBackend->mSettings->SetVolume(group, volume);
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

// Stops the noise that StartCrowd started.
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
    case REACTION_CHEER:
        SoundBankManager::Get()->Play(SOUND_cheer, parm, 0, 0, 0);
        break;
    case REACTION_CHEER_APPLAUSE:
        SoundBankManager::Get()->Play(SOUND_cheerapls, parm, 0, 0, 0);
        break;
    case REACTION_OH:
        SoundBankManager::Get()->Play(SOUND_oh, parm, 0, 0, 0);
        break;
    case REACTION_BOO:
        SoundBankManager::Get()->Play(SOUND_boo, parm, 0, 0, 0);
        break;
    }
}

// Each bit of the mask allows one song.
void FrontendAudio::SetSongs(int mask)
{
    for (int i = 0; i < NUM_SONGS; i++) {
        SongPlayer::Get()->SetSongOn(i, (mask >> i) & 1 ? true : false);
    }
}

// Passes how excited the crowd is on to the crowd sounds.
void FrontendAudio::SetCrowdIntensity(float intensity)
{
    CrowdSounds::Get()->SetIntensity(intensity, true);
}

// The audio starts switched off, with no mode in use.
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

// The audio system is made the first time something asks for it.
AudioSystem* AudioSystem::Get()
{
    if (!gAudioSystem) {
        gAudioSystem = new ((cMemHeap*)0) AudioSystem;
    }
    return gAudioSystem;
}

// Destroy takes the parts down before it deletes the system.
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

// Switches every part of the audio on.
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
            gRenderManager->DrawLoadingProgress(2, 1.2f / 20.5f);
            Commentary::Get()->Start();
            SongPlayer::Get()->Start();
            GameSounds::Get()->Start();
            gRenderManager->DrawLoadingProgress(2, 4.7f / 20.5f);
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
        cSndMixer::Find(kMixerNameHash)->Apply();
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

// Runs once a frame. gAudioStartDelay holds the audio still for that many frames.
void AudioSystem::ClientSlot5()
{
    if (gAudioStartDelay > 0) {
        gAudioStartDelay--;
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
void AudioSystem::Update()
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

// True while a mode is in use and at least a part of what it needs is loaded.
bool AudioSystem::IsModeReady(int mode)
{
    return mEnabled == true && mModes[mode].mUsers && mModes[mode].mState >= AUDIO_STATE_PARTIAL;
}

// Init calls this before it starts the sound library.
bool AudioSystem::SetUpOutput()
{
    return SetUpVoices();
}

// Asks the sound library for 32 voices, and for its output mode 8.
bool AudioSystem::SetUpVoices()
{
    Snd::System::SetVoices((Snd::Device)0, 32);
    Snd::System::SetCompatibilityLevel((Snd::CompatibilityMode)0);
    Snd::System::SetOutputMode((Snd::OutputMode)8);
    return true;
}

// True once Enable has switched the audio on.
bool AudioSystem::IsEnabled()
{
    return mEnabled;
}
