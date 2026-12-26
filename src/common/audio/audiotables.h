// audiotables.h: the settings of the audio, as tables: the files of every bank, stream and song, how each
// sound is played, and what each part of the game loads. The file's name is ours.
#ifndef AUDIOTABLES_H
#define AUDIOTABLES_H

#include "common/audio/audio.h"
#include "common/audio/soundbank.h"
#include "common/audio/tpevents.h"
#include "common/database/databasetablemanager.h"

// How each mode sets up the four channels of streamed sound. Every mode has the same.
static const StreamChannelInfo gStreamChannelInfo[NUM_AUDIO_MODES][NUM_STREAM_CHANNELS] = {
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
    {
        {"stream_pbp", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_pa", 1.0f, 32, 32, 80 * 1024, STREAM_TYPE_FILE},
        {"stream_crwd", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
        {"stream_ambient", 0.0f, 0, 0, 115 * 1024, STREAM_TYPE_CROWD},
    },
};

// The three voices of the umpire.
static const UmpireBankPath gUmpireBankPaths[3] = {
    {"AUDIO/AEMS/UMPA.ABK"},
    {"AUDIO/AEMS/UMPB.ABK"},
    {"AUDIO/AEMS/UMPC.ABK"},
};

// The crowd banks from a full ballpark down to a quarter of one.
static const CrowdBankPaths gCrowdBankPaths[NUM_CROWD_LEVELS] = {
    {"AUDIO/AEMS/CROWD4A.ABK", "AUDIO/AEMS/CROWD4B.ABK", "AUDIO/AEMS/CROWD4A.AST"},
    {"AUDIO/AEMS/CROWD3A.ABK", "AUDIO/AEMS/CROWD3B.ABK", "AUDIO/AEMS/CROWD3A.AST"},
    {"AUDIO/AEMS/CROWD2A.ABK", "AUDIO/AEMS/CROWD2B.ABK", "AUDIO/AEMS/CROWD2A.AST"},
    {"AUDIO/AEMS/CROWD1A.ABK", "AUDIO/AEMS/CROWD1B.ABK", "AUDIO/AEMS/CROWD1A.AST"},
};

// The sound banks. The menus' bank has the pause menu's in its place while a game is on.
static const SoundBankInfo gSoundBankInfo[NUM_SOUND_BANKS] = {
    {"bank_ump", "AUDIO/AEMS/UMPA.ABK",
     {false, false, false, false, false, true, false, false},
     -1, SoundBank::TYPE_AEMS, false, "none", 0},
    {"bank_fe", "AUDIO/ORCA/ZSNDFRNT.GEN",
     {false, true, true, true, false, true, true, false},
     bank_pause_sfx, SoundBank::TYPE_SND, false, "none", 0},
    {"bank_baseball_sfx", "AUDIO/AEMS/SFXB.ABK",
     {false, true, true, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, false, "none", 0},
    {"bank_pause_sfx", "AUDIO/ORCA/PAUSESFX.BNK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_SND, false, "none", 0},
    {"bnk_common_sfx", "AUDIO/AEMS/SFXA.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, false, "none", 0},
    {"bank_vendor", "AUDIO/AEMS/VENDOR.ABK",
     {false, false, false, false, false, false, true, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/VENDOR.AST", 0},
    {"bank_bat_ditty", "AUDIO/AEMS/BATDIT.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/BATDIT.AST", 0},
    {"bank_heckle_a", "AUDIO/AEMS/HECKLEA.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/HECKLEA.AST", 0},
    {"bank_heckle_b", "AUDIO/AEMS/HECKLEB.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/HECKLEB.AST", 0},
    {"bank_heckle_c", "AUDIO/AEMS/HECKLEC.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/HECKLEC.AST", 0},
    {"bank_heckle_d", "AUDIO/AEMS/HECKLED.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/HECKLED.AST", 0},
    {"bank_heckle_e", "AUDIO/AEMS/HECKLEE.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/HECKLEE.AST", 0},
    {"bank_baseball_crowd", "AUDIO/AEMS/CROWDB.ABK",
     {false, true, true, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, false, "none", 0},
    {"bnk_common_crowd", "AUDIO/AEMS/CROWDA.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/CROWDA.AST", 0},
    {"bnk_batmini", "AUDIO/AEMS/BATMINI.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/BATMINI.AST", 0},
    {"bnk_ptcmini", "AUDIO/AEMS/PTCMINI.ABK",
     {false, false, false, false, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/PTCMINI.AST", 0},
    {"bank_vndrcbp", "AUDIO/AEMS/VNDRCBP.ABK",
     {false, false, false, true, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, true, "AUDIO/AEMS/VNDRCBP.AST", 0},
    {"bank_minicmn", "AUDIO/AEMS/MINICOM.ABK",
     {false, false, false, true, false, false, false, false},
     -1, SoundBank::TYPE_AEMS, false, "", 0},
};

// Every tuned volume, in the order of cSndMixer's. One without a function is not a sound event's.
static const VolumeInfo gVolumeInfo[NUM_SOUND_VOLUMES] = {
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

// The sounds: up to SOUND_doubleplay_roadbatting events of the sound event system, and then patches of the
// menus' bank, each with the patch that stands for it in the pause menu's.
static const SoundInfo gSoundInfo[NUM_SOUNDS] = {
    {0, 4, 52, bnk_common_sfx, 0, VOLUME_BallHitVol}, // SOUND_bat_hit
    {0, 4, 52, bank_baseball_sfx, 0, VOLUME_BatDropVol}, // SOUND_bat_drop
    {0, 4, 52, bank_baseball_sfx, 0, VOLUME_BatBreakVol}, // SOUND_bat_break
    {0, 4, 55, bnk_common_sfx, 0, VOLUME_BatBuntVol}, // SOUND_bat_bunt
    {0, 4, 62, bank_baseball_sfx, 0, VOLUME_RegThrowVol}, // SOUND_reg_throw
    {0, 4, 62, bnk_common_sfx, 0, VOLUME_PitchThrowVol}, // SOUND_pitcher_throw
    {0, 4, 58, bank_baseball_sfx, 0, VOLUME_RegCatchVol}, // SOUND_reg_catch
    {0, 4, 58, bnk_common_sfx, 0, VOLUME_BackCatchVol}, // SOUND_backcatcher_catch_pitch
    {0, 4, 66, bnk_common_sfx, 0, VOLUME_BallWallHitVol}, // SOUND_ball_hit_stadium_wall
    {0, 4, 66, bnk_common_sfx, 0, VOLUME_BallBounceVol}, // SOUND_ball_bounce
    {0, 4, 66, bank_baseball_sfx, 0, VOLUME_HitByPitchVol}, // SOUND_hit_by_pitch
    {0, 3, 66, bank_baseball_sfx, 0, VOLUME_CollisionVol}, // SOUND_collision
    {0, 4, 65, bnk_common_sfx, 0, VOLUME_BatSwingVol}, // SOUND_bat_swing
    {0, 3, 0, bnk_common_sfx, 0, VOLUME_HelmetHitVol}, // SOUND_helmet_hit
    {0, 3, 0, bank_baseball_sfx, 0, VOLUME_FoulPoleInGameVol}, // SOUND_foul_pole
    {1, 3, 0, bank_minicmn, 10, VOLUME_HecklesVol}, // SOUND_scorebarup
    {1, 3, 0, bank_minicmn, 10, VOLUME_HecklesVol}, // SOUND_scorebardown
    {0, 0, 0, bank_minicmn, 0, VOLUME_ScoreBarAppearVol}, // SOUND_scorebarappear
    {0, 0, 0, bank_minicmn, 0, VOLUME_RoundPassed}, // SOUND_round_passed
    {0, 3, 0, bnk_batmini, 0, VOLUME_WoodImpactVol}, // SOUND_wood_impact
    {0, 3, 0, bnk_batmini, 0, VOLUME_MetalImpactVol}, // SOUND_metal_impact
    {0, 3, 0, bnk_batmini, 0, VOLUME_ChainlinkFenceVol}, // SOUND_chainlinkfence_impact
    {0, 1, 0, bnk_batmini, 0, VOLUME_NumbersUpVol}, // SOUND_numbersup
    {0, 1, 0, bnk_batmini, 0, VOLUME_NumbersDownVol}, // SOUND_numbersdown
    {0, 1, 0, bnk_batmini, 0, VOLUME_NumbersRedVol}, // SOUND_numbersred
    {0, 3, 0, bnk_batmini, 0, VOLUME_TrampolineVol}, // SOUND_trampoline_impact
    {1, 3, 0, bnk_batmini, 0, VOLUME_Lawnmower1Vol}, // SOUND_lawnmower1
    {1, 3, 0, bnk_batmini, 0, VOLUME_Lawnmower2Vol}, // SOUND_lawnmower2
    {1, 3, 0, bnk_batmini, 0, VOLUME_Lawnmower3Vol}, // SOUND_lawnmower3
    {0, 1, 0, bnk_batmini, 0, VOLUME_RewardSfxVol}, // SOUND_reward_sfx
    {1, 0, 0, bnk_batmini, 0, VOLUME_AmbienceVol}, // SOUND_ambience
    {0, 3, 0, bnk_batmini, 0, VOLUME_BallHitGroundVol}, // SOUND_ball_hit_ground
    {0, 3, 0, bnk_batmini, 0, VOLUME_FoulPoleVol}, // SOUND_foul_pole_batmini
    {0, 3, 0, bnk_batmini, 0, VOLUME_FoulWallVol}, // SOUND_foul_wall
    {0, 0, 0, bnk_batmini, 0, VOLUME_PitchCountVol}, // SOUND_pitchcount
    {0, 0, 0, bnk_batmini, 0, VOLUME_ZoneVol}, // SOUND_zone
    {0, 0, 0, bnk_batmini, 0, VOLUME_FoulBall}, // SOUND_foulball
    {0, 0, 0, bnk_batmini, 0, VOLUME_RoundFailed}, // SOUND_round_failed
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_GridHitVol}, // SOUND_grid_hit
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_Blocks1MoveVol}, // SOUND_blocks1_move
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_Blocks2MoveVol}, // SOUND_blocks2_move
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_WrongPitchVol}, // SOUND_wrong_pitch
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_MissGridVol}, // SOUND_miss_grid
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_CheckpointVol}, // SOUND_checkpoint
    {0, 3, 0, bnk_ptcmini, 0, VOLUME_PitchThrowVol}, // SOUND_pitcher_throw_ptcmini
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_CrowdAmbienceVol}, // SOUND_crowd_ambience_pitchmini
    {0, 1, 0, bnk_ptcmini, 0, VOLUME_LowscoreIN}, // SOUND_lowscoreIN
    {0, 1, 0, bnk_ptcmini, 0, VOLUME_HicoreVol}, // SOUND_hiscore
    {0, 0, 0, bank_minicmn, 0, VOLUME_RandompenVol}, // SOUND_randompen
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_TimerFiveVol}, // SOUND_timerfive
    {0, 0, 0, bnk_ptcmini, 0, VOLUME_TimerVol}, // SOUND_timer
    {0, 3, 44, bnk_common_sfx, 0, VOLUME_SlideVol}, // SOUND_slide
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_ApplauseVol}, // SOUND_applause
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_CheerVol}, // SOUND_cheer
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_CheerAppVol}, // SOUND_cheerapls
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_CheerShortAppVol}, // SOUND_cheerapplsSHORT
    {0, 2, 0, bank_baseball_crowd, 0, VOLUME_BooVol}, // SOUND_boo
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_OhVol}, // SOUND_oh
    {0, 2, 0, bank_baseball_crowd, 0, VOLUME_OhBooVol}, // SOUND_ohboos
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_OhCheer}, // SOUND_ohcheers
    {0, 2, 0, bnk_common_crowd, 0, VOLUME_OhApplause}, // SOUND_ohappls
    {0, 1, 0, bnk_common_crowd, 0, VOLUME_OhVol}, // SOUND_angry
    {1, 2, 0, bank_baseball_crowd, 0, VOLUME_AnticipationVol}, // SOUND_anticipation
    {1, 2, 0, bank_baseball_crowd, 0, VOLUME_FullCountApplsV}, // SOUND_full_count
    {0, 0, 13, bank_ump, 0, VOLUME_UMPVolume}, // SOUND_Umpire
    {1, 1, 0, bnk_common_crowd, 0, VOLUME_CrowdLowStreamVol}, // SOUND_crowds
    {0, 1, 0, bnk_common_crowd, 0, VOLUME_CrowdLowStreamVol}, // SOUND_crowd_reset
    {1, 1, 0, bnk_common_crowd, 0, VOLUME_CrowdLowStreamVol}, // SOUND_excited_stay
    {1, 1, 0, bnk_common_crowd, 0, VOLUME_CrowdLowStreamVol}, // SOUND_angry_stay
    {1, 0, 0, bnk_common_crowd, 0, -1}, // SOUND_speech
    {1, 0, 0, bnk_common_crowd, 0, -1}, // SOUND_broadcast_music
    {1, 0, 0, bnk_common_crowd, 0, -1}, // SOUND_game_start
    {0, 1, 0, bank_bat_ditty, 0, VOLUME_BatDittyVol}, // SOUND_batter_dit
    {0, 1, 0, bank_bat_ditty, 0, VOLUME_BatDittyVol}, // SOUND_batter_ditty_kill
    {0, 0, 0, bank_vendor, 0, VOLUME_VendorsVol}, // SOUND_vendor_generic
    {0, 1, 0, bank_vendor, 0, VOLUME_VendorsVol}, // SOUND_vendor_specific
    {0, 1, 0, bank_vndrcbp, 0, VOLUME_VendorsVol}, // SOUND_vendor_create_ballpark
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_ball_pos
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_pitcher_ball_neg
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_walk
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_batter_walk
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_looking_strikeout
    {0, 1, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_batter_looking_strikeout
    {0, 1, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_reached_base_specific
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_looking_strike
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_end_of_game_neg_generic
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_end_of_game_pos_generic
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_fielding_error
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_spectacular_catch
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_spectacular_throw
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_bean
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_batter_bean
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_general
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_pitcher_general
    {0, 1, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_specific
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_homerun
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_team_jeering
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_reached_base_general
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_home_batter_intentional_walk
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_batter_intentional_walk
    {0, 0, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_player_injured
    {0, 1, 0, bank_heckle_a, 0, VOLUME_HecklesVol}, // SOUND_road_batter_strikeout
    {0, 1, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_road_player_taunting_specific
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_home_batter_nearly_bean
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_road_batter_nearly_bean
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_poor_runner
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_poor_hitter
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_poor_fielding
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_poor_pitcher
    {0, 1, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_home_pitcher_specific
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_home_batter_intentional_ball
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_intentional_ball_generic
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_home_run_scored
    {0, 0, 0, bank_heckle_b, 0, VOLUME_HecklesVol}, // SOUND_road_run_scored
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_road_player_general_out
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_road_team_general_out
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_home_attempt_steal
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_road_attempt_steal
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_home_batter_swinging_strike
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_home_subbed_relief
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_home_subbed_starter_neg
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_home_subbed_starter
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_road_subbed_relief
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_road_subbed_starter
    {0, 0, 0, bank_heckle_c, 0, VOLUME_HecklesVol}, // SOUND_throw_error
    {0, 0, 0, bank_heckle_d, 0, VOLUME_HecklesVol}, // SOUND_home_plyr_ump_argue
    {0, 0, 0, bank_heckle_d, 0, VOLUME_HecklesVol}, // SOUND_ump_bad_call_generic
    {0, 0, 0, bank_heckle_d, 0, VOLUME_HecklesVol}, // SOUND_pitch_ump_bad_call
    {0, 0, 0, bank_heckle_d, 0, VOLUME_HecklesVol}, // SOUND_road_plyr_ump_argue
    {0, 0, 0, bank_heckle_d, 0, VOLUME_HecklesVol}, // SOUND_wild_pitch_road
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_wild_pitch_home
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_road_batter_looking_strike
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_road_homerun
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_home_player_injured
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_road_batter_intentional_ball
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_home_neg
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_home_pos
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_home_neutral
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_road_neg
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_road_pos
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_mound_visit_road_neutral
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_check_swing_home_pos
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_check_swing_home_neg
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_check_swing_road_pos
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_check_swing_road_neg
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_ejection_home
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_ejection_road
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_warning_home
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_warning_road
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_pickoff_attempt_homebatting
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_pickoff_attempt_roadbatting
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_doubleplay_homebatting
    {0, 0, 0, bank_heckle_e, 0, VOLUME_HecklesVol}, // SOUND_doubleplay_roadbatting
    {0, 0, 0, bank_fe, 2, VOLUME_FeSfxVolume}, // 0x99
    {0, 0, 0, bank_fe, 2, VOLUME_FeSfxVolume}, // 0x9a
    {0, 0, 1, bank_fe, 3, VOLUME_FeSfxVolume}, // 0x9b
    {0, 0, 1, bank_fe, 3, VOLUME_FeSfxVolume}, // 0x9c
    {0, 0, 4, bank_fe, 1, VOLUME_FeSfxVolume}, // 0x9d
    {0, 0, 6, bank_fe, 4, VOLUME_FeSfxVolume}, // 0x9e
    {0, 0, 6, bank_fe, 4, VOLUME_FeSfxVolume}, // 0x9f
    {0, 0, 7, bank_fe, 5, VOLUME_FeSfxVolume}, // 0xa0
    {0, 0, 2, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa1
    {0, 0, 6, bank_fe, 2, VOLUME_FeSfxVolume}, // 0xa2
    {0, 0, 6, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa3
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa4
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa5
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa6
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa7
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa8
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xa9
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xaa
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xab
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xac
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xad
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xae
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xaf
    {0, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xb0
    {1, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xb1
    {1, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xb2
    {1, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xb3
    {1, 0, 0, bank_fe, 1, VOLUME_FeSfxVolume}, // 0xb4
};

// The songs, and the short pieces that the loading screens play of them.
static const SongFiles gSongFiles[NUM_SONGS] = {
    {"AUDIO/MUSIC/MENU1.ASF", "AUDIO/FELOOP/LOAD1.BNK"},
    {"AUDIO/MUSIC/MENU2.ASF", "AUDIO/FELOOP/LOAD2.BNK"},
    {"AUDIO/MUSIC/MENU3.ASF", "AUDIO/FELOOP/LOAD3.BNK"},
    {"AUDIO/MUSIC/MENU4.ASF", "AUDIO/FELOOP/LOAD4.BNK"},
    {"AUDIO/MUSIC/MENU5.ASF", "AUDIO/FELOOP/LOAD5.BNK"},
    {"AUDIO/MUSIC/MENU6.ASF", "AUDIO/FELOOP/LOAD6.BNK"},
    {"AUDIO/MUSIC/MENU7.ASF", "AUDIO/FELOOP/LOAD7.BNK"},
    {"AUDIO/MUSIC/MENU8.ASF", "AUDIO/FELOOP/LOAD8.BNK"},
    {"AUDIO/MUSIC/MENU9.ASF", "AUDIO/FELOOP/LOAD9.BNK"},
};

// The volume in the options that each kind of speech goes by.
static const int gSpeechVolumeGroups[NUM_SPEECH_VOLUMES] = {
    VOLUME_GROUP_COMMENTARY,
    VOLUME_GROUP_CROWD,
    VOLUME_GROUP_CROWD,
    VOLUME_GROUP_MUSIC,
    VOLUME_GROUP_CROWD,
    VOLUME_GROUP_CROWD,
    VOLUME_GROUP_CROWD,
    VOLUME_GROUP_CROWD,
};

// The recordings of the speech library.
static const StreamInfo gStreamInfo[NUM_STREAMS] = {
    {"pbp_speech",
     "AUDIO/SPCH_PBP/PBPHDR.OFF",
     "AUDIO/SPCH_PBP/PBPDAT.OFF",
     "AUDIO/SPCH_PBP/PBPHDR.BIG",
     "AUDIO/SPCH_PBP/PBPDAT.BIG",
     "AUDIO/SPCH_PBP/EVENTS.EVT",
     0, 100, 200, 8, STREAM_CHANNEL_SPEECH},
    {"pa_speech",
     "AUDIO/SPCH_PA/PAHDR.OFF",
     "AUDIO/SPCH_PA/PADAT.OFF",
     "AUDIO/SPCH_PA/PAHDR.BIG",
     "AUDIO/SPCH_PA/PADAT.BIG",
     "AUDIO/SPCH_PA/EVENTS.EVT",
     1, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"chants",
     "AUDIO/CHANTS/CHANTHDR.OFF",
     "AUDIO/CHANTS/CHANTDAT.OFF",
     "AUDIO/CHANTS/CHANTHDR.BIG",
     "AUDIO/CHANTS/CHANTDAT.BIG",
     "AUDIO/CHANTS/EVENTS.EVT",
     2, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"broadcast_music",
     "AUDIO/BDCST_MX/BDCSTHDR.OFF",
     "AUDIO/BDCST_MX/BDCSTDAT.OFF",
     "AUDIO/BDCST_MX/BDCSTHDR.BIG",
     "AUDIO/BDCST_MX/BDCSTDAT.BIG",
     "AUDIO/BDCST_MX/EVENTS.EVT",
     5, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"rally",
     "AUDIO/RALLY/RALLYHDR.OFF",
     "AUDIO/RALLY/RALLYDAT.OFF",
     "AUDIO/RALLY/RALLYHDR.BIG",
     "AUDIO/RALLY/RALLYDAT.BIG",
     "AUDIO/RALLY/EVENTS.EVT",
     3, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"homerun_sfx",
     "AUDIO/HMRN_SFX/HSFXHDR.OFF",
     "AUDIO/HMRN_SFX/HSFXDAT.OFF",
     "AUDIO/HMRN_SFX/HSFXHDR.BIG",
     "AUDIO/HMRN_SFX/HSFXDAT.BIG",
     "AUDIO/HMRN_SFX/EVENTS.EVT",
     4, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"player_chatter",
     "AUDIO/PLYR_CHT/PLCHTHDR.OFF",
     "AUDIO/PLYR_CHT/PLCHTDAT.OFF",
     "AUDIO/PLYR_CHT/PLCHTHDR.BIG",
     "AUDIO/PLYR_CHT/PLCHTDAT.BIG",
     "AUDIO/PLYR_CHT/EVENTS.EVT",
     6, 100, 200, 8, STREAM_CHANNEL_MUSIC},
    {"stadium_spec_sfx",
     "AUDIO/STADIUM/STDMHDR.OFF",
     "AUDIO/STADIUM/STDMDAT.OFF",
     "AUDIO/STADIUM/STDMHDR.BIG",
     "AUDIO/STADIUM/STDMDAT.BIG",
     "AUDIO/STADIUM/EVENTS.EVT",
     7, 100, 200, 8, STREAM_CHANNEL_MUSIC},
};

// What each part of the game loads and switches on.
static const AudioModeInfo gAudioModeInfo[NUM_AUDIO_MODES] = {
    {"AUDIOMODE_FE", true, false, true, 0, true, true,
     {true, true, true, false, true, false, true, false, false, false, false, false, true, true, false, false,
      false, false},
     {false, false, false, false, true, false, false, false},
     {false, true, true, true}},
    {"AUDIOMODE_BMG", true, false, true, 1, true, false,
     {false, false, false, true, true, false, true, false, false, false, false, false, false, false, true,
      false, false, true},
     {false, false, false, false, false, false, false, false},
     {false, true, true, true}},
    {"AUDIOMODE_SPLITSCREENDERBY", true, false, true, 1, true, true,
     {false, false, false, true, true, false, true, false, false, false, false, false, true, true, false,
      false, false, false},
     {false, false, false, false, false, false, false, false},
     {false, true, true, true}},
    {"AUDIOMODE_BASEBALL", true, true, true, 0, false, true,
     {true, false, true, true, true, true, true, false, false, false, false, false, true, true, false, false,
      false, false},
     {true, true, true, true, true, true, true, true},
     {true, true, true, true}},
    {"AUDIOMODE_FE_TITLE", true, true, true, 0, true, true,
     {false, true, false, false, false, false, true, false, false, false, false, false, false, false, false,
      false, false, false},
     {false, false, false, false, false, false, false, false},
     {false, false, false, false}},
    {"AUDIOMODE_PMG", true, false, true, 1, true, false,
     {false, false, false, true, false, false, true, false, false, false, false, false, false, false, false,
      true, false, true},
     {false, false, false, false, false, false, false, false},
     {false, true, false, false}},
    {"AUDIOMODE_CREATE_BALLPARK", true, true, true, 0, false, true,
     {true, false, true, true, true, false, true, false, false, false, false, false, true, true, false, false,
      true, false},
     {true, true, true, true, true, true, true, true},
     {true, true, true, true}},
    {"AUDIOMODE_FMG", true, false, true, 1, true, false,
     {false, false, false, true, true, false, false, false, false, false, false, false, false, false, true,
      true, false, false},
     {false, false, false, false, false, false, false, false},
     {false, true, false, false}},
};

// The club whose ballpark each stadium is, by its number in the recordings.
static const int gBallparkTeams[NUM_BALLPARKS] = {
    4, 1, 15, 25, 30, 7, 16, 17, 11, 21, 9, 6, 8, 23, 22, 2, 10, 18, 24, 27, 44, 3, 19, 29, 14, 13, 26, 5, 20,
    12, 32, 42, 0, 33, 11, 34, 35, 31, 37, 28, 38, 43, 39, 40, 41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

#endif
