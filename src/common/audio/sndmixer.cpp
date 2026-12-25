// The tuned numbers of the audio: the volume of every sound, and the limits the commentary judges a
// play by. The file's name is ours.
#include "common/audio/audioaimixer.h"
#include "common/audio/sndmixer.h"

#include "common/audio/audio.h"

extern const int gSpeechVolumeGroups[NUM_SPEECH_VOLUMES];
extern const char* gAudioAITag;

// Every volume is 0 until the tuning record is loaded.
cSndMixer::cSndMixer() : cTunables(0x9A0B3B52)
{
    for (int i = 0; i < NUM_SOUND_VOLUMES; i++) {
        mVolumes[i] = 0.0f;
    }
    for (int i = 0; i < NUM_SPEECH_VOLUMES; i++) {
        mSpeechVolumes[i] = 0.0f;
        mFrontendSpeechVolumes[i] = 0.0f;
    }
    mMasterVolume = 100;
}

// Gives each volume its name, its group and its limits in the tuning record.
void cSndMixer::Register()
{
    SetTag("aud");
    BeginGroup("Volume");
    AddInt("MasterVolume", &mMasterVolume, 0, 0);
    AddFloat("PBPVolume%", &mSpeechVolumes[VOLUME_PBPVolume], "0.0, 1.0, 2", 0);
    AddFloat("PAVolume%", &mSpeechVolumes[VOLUME_PAVolume], "0.0, 1.0, 2", 0);
    AddFloat("ChantVolume%", &mSpeechVolumes[VOLUME_ChantVolume], "0.0, 1.0, 2", 0);
    AddFloat("BdCastMusicVol%", &mSpeechVolumes[VOLUME_BdCastMusicVol], "0.0, 1.0, 2", 0);
    AddFloat("OrganRallyVol%", &mSpeechVolumes[VOLUME_OrganRallyVol], "0.0, 1.0, 2", 0);
    AddFloat("HRSfxVol%", &mSpeechVolumes[VOLUME_HRSfxVol], "0.0, 1.0, 2", 0);
    AddFloat("PlayerChatVol%", &mSpeechVolumes[VOLUME_PlayerChatVol], "0.0, 1.0, 2", 0);
    AddFloat("StadiumSfxVol%", &mSpeechVolumes[VOLUME_StadiumSfxVol], "0.0, 1.0, 2", 0);
    AddFloat("HecklesVol%", &mVolumes[VOLUME_HecklesVol], "0.0, 1.0, 2", 0);
    AddFloat("VendorsVol%", &mVolumes[VOLUME_VendorsVol], "0.0, 1.0, 2", 0);
    AddFloat("BatDittyVol%", &mVolumes[VOLUME_BatDittyVol], "0.0, 1.0, 2", 0);
    AddFloat("PitchThrowVol%", &mVolumes[VOLUME_PitchThrowVol], "0.0, 1.0, 2", 0);
    AddFloat("BackCatchVol%", &mVolumes[VOLUME_BackCatchVol], "0.0, 1.0, 2", 0);
    AddFloat("BallWallHitVol%", &mVolumes[VOLUME_BallWallHitVol], "0.0, 1.0, 2", 0);
    AddFloat("HitByPitchVol%", &mVolumes[VOLUME_HitByPitchVol], "0.0, 1.0, 2", 0);
    AddFloat("CollisionVol%", &mVolumes[VOLUME_CollisionVol], "0.0, 1.0, 2", 0);
    AddFloat("BallHitVol%", &mVolumes[VOLUME_BallHitVol], "0.0, 1.0, 2", 0);
    AddFloat("BatSwingVol%", &mVolumes[VOLUME_BatSwingVol], "0.0, 1.0, 2", 0);
    AddFloat("RegCatchVol%", &mVolumes[VOLUME_RegCatchVol], "0.0, 1.0, 2", 0);
    AddFloat("RegThrowVol%", &mVolumes[VOLUME_RegThrowVol], "0.0, 1.0, 2", 0);
    AddFloat("PitchWhooshVol%", &mVolumes[VOLUME_PitchWhooshVol], "0.0, 1.0, 2", 0);
    AddFloat("BatBuntVol%", &mVolumes[VOLUME_BatBuntVol], "0.0, 1.0, 2", 0);
    AddFloat("SlideVol%", &mVolumes[VOLUME_SlideVol], "0.0, 1.0, 2", 0);
    AddFloat("BallBounceVol%", &mVolumes[VOLUME_BallBounceVol], "0.0, 1.0, 2", 0);
    AddFloat("BatDropVol%", &mVolumes[VOLUME_BatDropVol], "0.0, 1.0, 2", 0);
    AddFloat("BatBreakVol%", &mVolumes[VOLUME_BatBreakVol], "0.0, 1.0, 2", 0);
    AddFloat("UMPVolume%", &mVolumes[VOLUME_UMPVolume], "0.0, 1.0, 2", 0);
    AddFloat("FeInGameSfxVol%", &mVolumes[VOLUME_FeInGameSfxVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdLowStreamVol%", &mVolumes[VOLUME_CrowdLowStreamVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdHighStreamVol%", &mVolumes[VOLUME_CrowdHighStreamVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdRAMVol%", &mVolumes[VOLUME_CrowdRAMVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdReactVol%", &mVolumes[VOLUME_CrowdReactVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdIntroTranVol%", &mVolumes[VOLUME_CrowdIntroTranVol], "0.0, 1.0, 2", 0);
    AddFloat("TensionVol%", &mVolumes[VOLUME_TensionVol], "0.0, 1.0, 2", 0);
    AddFloat("ApplauseVol%", &mVolumes[VOLUME_ApplauseVol], "0.0, 1.0, 2", 0);
    AddFloat("CheerVol%", &mVolumes[VOLUME_CheerVol], "0.0, 1.0, 2", 0);
    AddFloat("AnticipationVol%", &mVolumes[VOLUME_AnticipationVol], "0.0, 1.0, 2", 0);
    AddFloat("BooVol%", &mVolumes[VOLUME_BooVol], "0.0, 1.0, 2", 0);
    AddFloat("OhVol%", &mVolumes[VOLUME_OhVol], "0.0, 1.0, 2", 0);
    AddFloat("OhBooVol%", &mVolumes[VOLUME_OhBooVol], "0.0, 1.0, 2", 0);
    AddFloat("BooAfterOh%", &mVolumes[VOLUME_BooAfterOh], "0.0, 1.0, 2", 0);
    AddFloat("OhCheer%", &mVolumes[VOLUME_OhCheer], "0.0, 1.0, 2", 0);
    AddFloat("CheerAfterOh%", &mVolumes[VOLUME_CheerAfterOh], "0.0, 1.0, 2", 0);
    AddFloat("OhApplause%", &mVolumes[VOLUME_OhApplause], "0.0, 1.0, 2", 0);
    AddFloat("AplsAfterOh%", &mVolumes[VOLUME_AplsAfterOh], "0.0, 1.0, 2", 0);
    AddFloat("CheerAppVol%", &mVolumes[VOLUME_CheerAppVol], "0.0, 1.0, 2", 0);
    AddFloat("AppFollowCherV%", &mVolumes[VOLUME_AppFollowCherV], "0.0, 1.0, 2", 0);
    AddFloat("CheerShortAppVol%", &mVolumes[VOLUME_CheerShortAppVol], "0.0, 1.0, 2", 0);
    AddFloat("ShortAppFollowCherV%", &mVolumes[VOLUME_ShortAppFollowCherV], "0.0, 1.0, 2", 0);
    AddFloat("FullCountApplsV%", &mVolumes[VOLUME_FullCountApplsV], "0.0, 1.0, 2", 0);
    AddFloat("HelmetHitVol%", &mVolumes[VOLUME_HelmetHitVol], "0.0, 1.0, 2", 0);
    AddFloat("FoulPoleInGameVol%", &mVolumes[VOLUME_FoulPoleInGameVol], "0.0, 1.0, 2", 0);
    EndGroup("Volume");
    BeginGroup("MiniGameCommonVolume");
    AddFloat("ScoreBarVol%", &mVolumes[VOLUME_ScoreBarVol], "0.0, 1.0, 2", 0);
    AddFloat("ScoreBarAppearVol%", &mVolumes[VOLUME_ScoreBarAppearVol], "0.0, 1.0, 2", 0);
    AddFloat("RoundPassed%", &mVolumes[VOLUME_RoundPassed], "0.0, 1.0, 2", 0);
    EndGroup("MiniGameCommonVolume");
    BeginGroup("BMGVolume");
    AddFloat("WoodImpactVol%", &mVolumes[VOLUME_WoodImpactVol], "0.0, 1.0, 2", 0);
    AddFloat("MetalImpactVol%", &mVolumes[VOLUME_MetalImpactVol], "0.0, 1.0, 2", 0);
    AddFloat("Lawnmower1Vol%", &mVolumes[VOLUME_Lawnmower1Vol], "0.0, 1.0, 2", 0);
    AddFloat("Lawnmower2Vol%", &mVolumes[VOLUME_Lawnmower2Vol], "0.0, 1.0, 2", 0);
    AddFloat("Lawnmower3Vol%", &mVolumes[VOLUME_Lawnmower3Vol], "0.0, 1.0, 2", 0);
    AddFloat("RewardSfxVol%", &mVolumes[VOLUME_RewardSfxVol], "0.0, 1.0, 2", 0);
    AddFloat("ChainlinkFenceVol%", &mVolumes[VOLUME_ChainlinkFenceVol], "0.0, 1.0, 2", 0);
    AddFloat("NumbersUpVol%", &mVolumes[VOLUME_NumbersUpVol], "0.0, 1.0, 2", 0);
    AddFloat("NumbersDownVol%", &mVolumes[VOLUME_NumbersDownVol], "0.0, 1.0, 2", 0);
    AddFloat("NumbersRedVol%", &mVolumes[VOLUME_NumbersRedVol], "0.0, 1.0, 2", 0);
    AddFloat("TrampolineVol%", &mVolumes[VOLUME_TrampolineVol], "0.0, 1.0, 2", 0);
    AddFloat("AmbienceVol%", &mVolumes[VOLUME_AmbienceVol], "0.0, 1.0, 2", 0);
    AddFloat("RandomAmbVol%", &mVolumes[VOLUME_RandomAmbVol], "0.0, 1.0, 2", 0);
    AddFloat("BallHitGroundVol%", &mVolumes[VOLUME_BallHitGroundVol], "0.0, 1.0, 2", 0);
    AddFloat("FoulPoleVol%", &mVolumes[VOLUME_FoulPoleVol], "0.0, 1.0, 2", 0);
    AddFloat("FoulWallVol%", &mVolumes[VOLUME_FoulWallVol], "0.0, 1.0, 2", 0);
    AddFloat("PitchCountVol%", &mVolumes[VOLUME_PitchCountVol], "0.0, 1.0, 2", 0);
    AddFloat("ZoneVol%", &mVolumes[VOLUME_ZoneVol], "0.0, 1.0, 2", 0);
    AddFloat("FoulBall%", &mVolumes[VOLUME_FoulBall], "0.0, 1.0, 2", 0);
    AddFloat("RoundFailed%", &mVolumes[VOLUME_RoundFailed], "0.0, 1.0, 2", 0);
    AddFloat("BMGMusicVol%", &mVolumes[VOLUME_BMGMusicVol], "0.0, 1.0, 2", 0);
    EndGroup("BMGVolume");
    BeginGroup("PMGVolume");
    AddFloat("GridHitVol%", &mVolumes[VOLUME_GridHitVol], "0.0, 1.0, 2", 0);
    AddFloat("Blocks1MoveVol%", &mVolumes[VOLUME_Blocks1MoveVol], "0.0, 1.0, 2", 0);
    AddFloat("Blocks2MoveVol%", &mVolumes[VOLUME_Blocks2MoveVol], "0.0, 1.0, 2", 0);
    AddFloat("WrongPitchVol%", &mVolumes[VOLUME_WrongPitchVol], "0.0, 1.0, 2", 0);
    AddFloat("MissGridVol%", &mVolumes[VOLUME_MissGridVol], "0.0, 1.0, 2", 0);
    AddFloat("CheckpointVol%", &mVolumes[VOLUME_CheckpointVol], "0.0, 1.0, 2", 0);
    AddFloat("CrowdAmbienceVol%", &mVolumes[VOLUME_CrowdAmbienceVol], "0.0, 1.0, 2", 0);
    AddFloat("LowscoreIN%", &mVolumes[VOLUME_LowscoreIN], "0.0, 1.0, 2", 0);
    AddFloat("HicoreVol%", &mVolumes[VOLUME_HicoreVol], "0.0, 1.0, 2", 0);
    AddFloat("RandompenVol%", &mVolumes[VOLUME_RandompenVol], "0.0, 1.0, 2", 0);
    AddFloat("TimerFiveVol%", &mVolumes[VOLUME_TimerFiveVol], "0.0, 1.0, 2", 0);
    AddFloat("TimerVol%", &mVolumes[VOLUME_TimerVol], "0.0, 1.0, 2", 0);
    AddFloat("PMGMusicVol%", &mVolumes[VOLUME_PMGMusicVol], "0.0, 1.0, 2", 0);
    EndGroup("PMGVolume");
    BeginGroup("FEVolume");
    AddFloat("FeSfxVolume%", &mVolumes[VOLUME_FeSfxVolume], "0.0, 1.0, 2", 0);
    AddFloat("MusicVolume%", &mVolumes[VOLUME_MusicVolume], "0.0, 1.0, 2", 0);
    AddFloat("FE_UmpVol%", &mVolumes[VOLUME_FE_UmpVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_OrganVol%", &mFrontendSpeechVolumes[VOLUME_OrganRallyVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_PAVol%", &mFrontendSpeechVolumes[VOLUME_PAVolume], "0.0, 1.0, 2", 0);
    AddFloat("FE_BuntVol%", &mVolumes[VOLUME_FE_BuntVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_BatVol%", &mVolumes[VOLUME_FE_BatVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_BackCatchVol%", &mVolumes[VOLUME_FE_BackCatchVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_SlideVol%", &mVolumes[VOLUME_FE_SlideVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CrwdRAMVol%", &mVolumes[VOLUME_FE_CrwdRAMVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CrwdLowVol%", &mVolumes[VOLUME_FE_CrwdLowVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CrwdHighVol%", &mVolumes[VOLUME_FE_CrwdHighVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CrwdReactVol%", &mVolumes[VOLUME_FE_CrwdReactVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CrwdIntroVol%", &mVolumes[VOLUME_FE_CrwdIntroVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_TensionVol%", &mVolumes[VOLUME_FE_TensionVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CheerVol%", &mVolumes[VOLUME_FE_CheerVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_CheerApplsVol%", &mVolumes[VOLUME_FE_CheerApplsVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_AppFollowCherVol%", &mVolumes[VOLUME_FE_AppFollowCherVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_BooVol%", &mVolumes[VOLUME_FE_BooVol], "0.0, 1.0, 2", 0);
    AddFloat("FE_OhVol%", &mVolumes[VOLUME_FE_OhVol], "0.0, 1.0, 2", 0);
    EndGroup("FEVolume");
}

// The record holds nothing to free.
cSndMixer::~cSndMixer()
{
}

// Tuning records are found by a hash of their name.
cSndMixer* cSndMixer::Find(unsigned int nameHash)
{
    return (cSndMixer*)cTunablesList::Get()->Find(0x9A0B3B52, nameHash, 0);
}

// Makes an empty record of the same kind.
cTunables* cSndMixer::Create()
{
    return new (gMainHeap) cSndMixer;
}

// New volumes take effect at once.
void cSndMixer::Slot8(unsigned int nameHash)
{
    Apply();
}

// The menus and the ballpark have their own volumes for the same sounds.
void cSndMixer::Apply()
{
    ApplyMaster();
    if (!AudioSystem::Get()->IsModeReady(AUDIOMODE_BASEBALL)
        && !AudioSystem::Get()->IsModeReady(AUDIOMODE_CREATE_BALLPARK)
        && !AudioSystem::Get()->IsModeReady(AUDIOMODE_SPLITSCREENDERBY)
        && !AudioSystem::Get()->IsModeReady(AUDIOMODE_BMG)
        && !AudioSystem::Get()->IsModeReady(AUDIOMODE_PMG)
        && !AudioSystem::Get()->IsModeReady(AUDIOMODE_FMG)) {
        ApplyFrontendSpeech();
        ApplyFrontendSounds();
    } else {
        ApplySpeech();
        ApplyGameSounds();
        SoundBankManager::Get()->SetVolume(GetPercent(mVolumes[VOLUME_FeSfxVolume], gVolumeInfo[VOLUME_FeSfxVolume].mGroup), VOLUME_FeSfxVolume);
    }
    ApplyMusic();
}

// Sets the volume of each kind of speech in the ballpark.
void cSndMixer::ApplySpeech()
{
    for (int i = 0; i < NUM_SPEECH_VOLUMES; i++) {
        int percent = GetPercent(mSpeechVolumes[i], gSpeechVolumeGroups[i]);
        Commentary::Get()->SetVolume(i, percent);
    }
}

// The menus use only the organ and the stadium announcer.
void cSndMixer::ApplyFrontendSpeech()
{
    int percent = GetPercent(mFrontendSpeechVolumes[VOLUME_OrganRallyVol], gSpeechVolumeGroups[VOLUME_OrganRallyVol]);
    Commentary::Get()->SetVolume(VOLUME_OrganRallyVol, percent);
    percent = GetPercent(mFrontendSpeechVolumes[VOLUME_PAVolume], gSpeechVolumeGroups[VOLUME_PAVolume]);
    Commentary::Get()->SetVolume(VOLUME_PAVolume, percent);
}

// The minigames have their own volumes for the music.
void cSndMixer::ApplyMusic()
{
    int percent;
    if (AudioSystem::Get()->IsModeReady(AUDIOMODE_PMG)) {
        percent = GetPercent(mVolumes[VOLUME_PMGMusicVol], VOLUME_GROUP_MUSIC);
    } else if (AudioSystem::Get()->IsModeReady(AUDIOMODE_BMG)) {
        percent = GetPercent(mVolumes[VOLUME_BMGMusicVol], VOLUME_GROUP_MUSIC);
    } else {
        percent = GetPercent(mVolumes[VOLUME_MusicVolume], VOLUME_GROUP_MUSIC);
    }
    SongPlayer::Get()->SetVolume(percent);
}

// Sets the volumes of the sounds of the ballpark and the minigames.
void cSndMixer::ApplyGameSounds()
{
    for (int i = 0; i < VOLUME_FeSfxVolume; i++) {
        SoundBankManager::Get()->SetVolume(GetPercent(mVolumes[i], gVolumeInfo[i].mGroup), i);
    }
}

// Sets the volumes that the menus use.
void cSndMixer::ApplyFrontendSounds()
{
    for (int i = VOLUME_FeSfxVolume; i < NUM_SOUND_VOLUMES; i++) {
        SoundBankManager::Get()->SetVolume(GetPercent(mVolumes[i], gVolumeInfo[i].mGroup), i);
    }
}

// The sound events take a master volume only once their interfaces are registered.
void cSndMixer::ApplyMaster()
{
    if (SoundBankManager::Get()->AreInterfacesRegistered() == true) {
        SoundBankManager::Get()->SetMasterVolume(mMasterVolume);
    }
}

// The commentary and the music do not follow the master volume.
int cSndMixer::GetPercent(float volume, int group)
{
    float level = volume > 1.0f ? 1.0f : (volume < 0.0f ? 0.0f : volume);
    int percent;
    if (group == VOLUME_GROUP_COMMENTARY || group == VOLUME_GROUP_MUSIC) {
        percent = (int)(level * gGroupVolumes[group] * 100.0f);
    } else {
        percent = (int)(level * gGroupVolumes[group] * mMasterVolume);
    }
    return percent;
}

// Sets how loud one group of sounds is, from 0 to 1, and works every volume out again.
void cSndMixer::SetGroupVolume(int group, float volume)
{
    float level = volume > 1.0f ? 1.0f : (volume < 0.0f ? 0.0f : volume);
    gGroupVolumes[group] = level;
    Apply();
}

// Sets the master volume, from 0 to 100, and works every volume out again.
void cSndMixer::SetMasterVolume(int percent)
{
    mMasterVolume = percent > 100 ? 100 : (percent < 0 ? 0 : percent);
    Apply();
}

// The limits before the tuning record is loaded. Most of them are 0.
cAudioAIMixer::cAudioAIMixer() : cTunables(0x871AE7A9)
{
    MaxCurveOnStrtHit = 0.0f;
    CenterFieldYawWidth = 25.0f;
    UpMiddleYawWidth = 14.0f;
    GapYawWidth = 8.0f;
    CloseToLineDist = 2.5f;
    CloseToLineYaw = 5.0f;
    InField = 1.0f;
    Shallow = 1.0f;
    MidDeepByondOutflder = 1.0f;
    LDMinVertical = 0.0f;
    LDMinHardSpeed = 0.0f;
    LDMaxWeakSpeed = 0.0f;
    GBMaxDistance = 0.0f;
    ChopperMaxDistance = 0.0f;
    ChopperMinPeak = 0.0f;
    RollerMaxSpeed = 0.0f;
    BouncerMaxSpeed = 0.0f;
    MaxBouncerDistance = 0.0f;
    DribblerMaxSpeed = 0.0f;
    MaxDribblerDistance = 0.0f;
    GBMinHardSpeed = 0.0f;
    GBMaxWeakSpeed = 0.0f;
    FBMinVertical = 0.0f;
    FBDistPeakRatio = 0.0f;
    BloopMinDistPeakRatio = 0.0f;
    BloopMaxDistPeakRatio = 0.0f;
    MinHighFlyBallPeak = 0.0f;
    FlyMinHardSpeed = 0.0f;
    FlyMaxWeakSpeed = 0.0f;
    PFMinVertical = 0.0f;
    PopUpInfieldExtension = 0.0f;
    CloseFoulDistance = 0.0f;
    CloseFoulYaw = 0.0f;
    NearWallDist = 0.0f;
    ClosePlayOutDist = 0.0f;
    ClosePlayOutCatchTimeDelta = 0.0f;
    EasyPlayOutDist = 90.0f;
    HeldBallSafeDist = 0.0f;
    InAinBallSafeDist = 0.0f;
    MinWildThrowError = 0.0f;
    MinLDPeak = 0.0f;
    OutFielderSpeed = 0.0f;
    InFielderRunSpeed = 0.0f;
    OutFielderDirectDist = 0.0f;
    InFielderDirectDist = 0.0f;
    PopFlyDirectDist = 0.0f;
}

// Gives each limit its name, its group and its range in the tuning record.
void cAudioAIMixer::Register()
{
    SetTag(gAudioAITag);
    BeginGroup("GeneralHitSpecs");
    AddFloat("MaxCurveOnStrtHit", &MaxCurveOnStrtHit, "1.0, 50.0, 2", 0);
    AddFloat("CenterFieldYawWidth", &CenterFieldYawWidth, "1.0, 50.0, 2", 0);
    AddFloat("UpMiddleYawWidth ", &UpMiddleYawWidth, "1.0, 50.0, 2", 0);
    AddFloat("GapYawWidth", &GapYawWidth, "1.0, 50.0, 2", 0);
    EndGroup("GeneralHitSpecs");
    BeginGroup("HitDepthCategory");
    AddFloat("InField", &InField, "1.0, 150.0, 2", 0);
    AddFloat("Shallow", &Shallow, "80.0, 250.0, 2", 0);
    AddFloat("MidDeepByondOutflder", &MidDeepByondOutflder, "0.0, 100.0, 2", 0);
    EndGroup("HitDepthCategory");
    BeginGroup("LineDriveSpecifications");
    AddFloat("LDMinVertical", &LDMinVertical, "0.0, 90.0, 2", 0);
    AddFloat("LDMinHardSpeed", &LDMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("LDMaxWeakSpeed", &LDMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("LineDriveSpecifications");
    BeginGroup("GroundBallSpecifications");
    AddFloat("GBMaxDistance", &GBMaxDistance, "0.0, 150.0, 2", 0);
    AddFloat("ChopperMaxDistance", &ChopperMaxDistance, "0.0, 100.0, 2", 0);
    AddFloat("ChopperMinPeak", &ChopperMinPeak, "0.0, 100.0, 2", 0);
    AddFloat("RollerMaxSpeed", &RollerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("BouncerMaxSpeed", &BouncerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("MaxBouncerDistance", &MaxBouncerDistance, "0.0, 100.0, 2", 0);
    AddFloat("DribblerMaxSpeed", &DribblerMaxSpeed, "0.0, 100.0, 2", 0);
    AddFloat("MaxDribblerDistance", &MaxDribblerDistance, "0.0, 100.0, 2", 0);
    AddFloat("GBMinHardSpeed", &GBMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("GBMaxWeakSpeed", &GBMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("GroundBallSpecifications");
    BeginGroup("FlyBallSpecifications");
    AddFloat("FBMinVertical", &FBMinVertical, "0.0, 90.0, 2", 0);
    AddFloat("FBDistPeakRatio", &FBDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("BloopMinDistPeakRatio", &BloopMinDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("BloopMaxDistPeakRatio", &BloopMaxDistPeakRatio, "0.0, 100.0, 2", 0);
    AddFloat("MinHighFlyBallPeak", &MinHighFlyBallPeak, "20.0, 150.0, 2", 0);
    AddFloat("FlyMinHardSpeed", &FlyMinHardSpeed, "0.0, 200.0, 2", 0);
    AddFloat("FlyMaxWeakSpeed", &FlyMaxWeakSpeed, "0.0, 100.0, 2", 0);
    EndGroup("FlyBallSpecifications");
    BeginGroup("PopFlySpecifications");
    AddFloat("PFMinVertical", &PFMinVertical, "45.0, 90.0, 2", 0);
    AddFloat("PopUpInfieldExtension", &PopUpInfieldExtension, "0.0, 50.0, 2", 0);
    EndGroup("PopFlySpecifications");
    BeginGroup("Fieldability");
    AddFloat("MinLDPeak", &MinLDPeak, "0.0, 50.0, 2", 0);
    AddFloat("OutFielderSpeed", &OutFielderSpeed, "0.0, 100.0, 2", 0);
    AddFloat("OutFielderDirectDist", &OutFielderDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("InFielderRunSpeed", &InFielderRunSpeed, "0.0, 100.0, 2", 0);
    AddFloat("InFielderDirectDist", &InFielderDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("PopFlyDirectDist", &PopFlyDirectDist, "0.0, 100.0, 2", 0);
    AddFloat("MinWildThrowError", &MinWildThrowError, "0.0, 1.0, 2", 0);
    EndGroup("Fieldability");
    BeginGroup("CloseStuff");
    AddFloat("CloseToLineDist", &CloseToLineDist, "1.0, 50.0, 2", 0);
    AddFloat("CloseToLineYaw", &CloseToLineYaw, "1.0, 20.0, 2", 0);
    AddFloat("CloseFoulDistance", &CloseFoulDistance, "0.0, 50.0, 2", 0);
    AddFloat("CloseFoulYaw", &CloseFoulYaw, "0.0, 10.0, 2", 0);
    AddFloat("NearWallDist", &NearWallDist, "0.0, 20.0, 2", 0);
    AddFloat("ClosePlayOutDist", &ClosePlayOutDist, "0.0, 10.0, 2", 0);
    AddFloat("ClosePlayOutCatchTimeDelta", &ClosePlayOutCatchTimeDelta, "0.0, 10.0, 2", 0);
    AddFloat("EasyPlayOutDist ", &EasyPlayOutDist, "0.0, 90.0, 2", 0);
    AddFloat("HeldBallSafeDist", &HeldBallSafeDist, "0.0, 100.0, 2", 0);
    AddFloat("InAinBallSafeDist", &InAinBallSafeDist, "0.0, 100.0, 2", 0);
    EndGroup("CloseStuff");
}

// The record holds nothing to free.
cAudioAIMixer::~cAudioAIMixer()
{
}

// Finds a record of limits by the hash of its name.
cAudioAIMixer* cAudioAIMixer::Find(unsigned int nameHash)
{
    return (cAudioAIMixer*)cTunablesList::Get()->Find(0x871AE7A9, nameHash, 0);
}

// Makes an empty record of the same kind.
cTunables* cAudioAIMixer::Create()
{
    return new (gMainHeap) cAudioAIMixer;
}

// The commentary uses only these four.
void cAudioAIMixer::Slot8(unsigned int nameHash)
{
    Commentary::Get()->SetCloseFoulDistance(CloseFoulDistance);
    Commentary::Get()->SetClosePlayOutDist(ClosePlayOutDist);
    Commentary::Get()->SetEasyPlayOutDist(EasyPlayOutDist);
    Commentary::Get()->SetInField(InField);
}
