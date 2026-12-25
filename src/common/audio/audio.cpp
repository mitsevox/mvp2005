// The audio system: starts the sound library and tells every part of the audio when the game moves
// from one mode to the next. The file's name is ours.
#include "common/audio/audio.h"
#include "common/audio/audiotables.h"
#include "common/audio/commentary.h"
#include "common/audio/crowd.h"
#include "common/audio/gamesounds.h"
#include "common/audio/sndmixer.h"

#include "realcore/realmem.h"
#include "snd/sndo.h"
#include "common/render/debugtext.h"
#include "common/render/native_render_api.h"

extern "C" int TIMER_getticks();
extern "C" int SNDSYS_vectortoreal();

AudioSystem* gAudioSystem = 0;
bool gShowTimerTicks = false;
const char* gAudioVersionPath = "version.txt";
int gAudioMode = -1;
int gAudioStartDelay = 0;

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
