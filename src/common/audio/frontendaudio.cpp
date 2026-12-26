// The sounds that the menus and the minigames ask for. The file's name is ours.
#include "common/audio/audio.h"
#include "common/audio/sndmixer.h"
#include "common/audio/scenesounds.h"
#include "common/audio/commentary.h"

#include "common/ai/scenes/scene.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "realcore/realmem.h"
#include "common/audio/speechevents.h"

// How each reaction of the crowd counts: 1 for a cheer, 0 for a sigh or a boo. The crowd does not react in the
// same way twice in a short time.
static const int gCrowdReactionKinds[4] = {1, 1, 0, 0};

FrontendAudio* gFrontendAudio = 0;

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
    mpMixer = cSndMixer::Find(kTestHash);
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
                Speech_OrganShortRally();
            }
            break;
        case 0xAA:
            if (Commentary::Get()->IsReady() && Commentary::Get()->HasRally()) {
                Speech_OrganShortRally();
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
                gDatabase->GetSavedGameOptions()->SetVolume(group, volume);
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
