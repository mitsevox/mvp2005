// The sound banks: which ones each part of the game keeps in memory, and how a sound in one of them is
// played. The file's name is ours.
#include "common/audio/soundbank.h"

#include <stdlib.h>

#include "common/assetmanager/assetmanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "snd/cmn/sndevents.h"
#include "common/audio/soundeventfunctions.h"
#include "common/audio/tpevents.h"

extern "C" int SNDbankpatpresent(int bhandle, int patnum);

// The functions of the sounds that start a sound event.
const SoundEventFunctions gSoundEventFunctions[SOUND_FRONTEND_FIRST] = {
    {Start_bat_hit, Update_bat_hit, Stop_bat_hit},
    {Start_bat_drop, Update_bat_drop, Stop_bat_drop},
    {Start_bat_break, Update_bat_break, Stop_bat_break},
    {Start_bat_bunt, Update_bat_bunt, Stop_bat_bunt},
    {Start_reg_throw, Update_reg_throw, Stop_reg_throw},
    {Start_pitcher_throw, Update_pitcher_throw, Stop_pitcher_throw},
    {Start_reg_catch, Update_reg_catch, Stop_reg_catch},
    {Start_backcatcher_catch_pitch, Update_backcatcher_catch_pitch, Stop_backcatcher_catch_pitch},
    {Start_ball_hit_stadium_wall, Update_ball_hit_stadium_wall, Stop_ball_hit_stadium_wall},
    {Start_ball_bounce, Update_ball_bounce, Stop_ball_bounce},
    {Start_hit_by_pitch, Update_hit_by_pitch, Stop_hit_by_pitch},
    {Start_collision, Update_collision, Stop_collision},
    {Start_bat_swing, Update_bat_swing, Stop_bat_swing},
    {Start_helmet_hit, Update_helmet_hit, Stop_helmet_hit},
    {Start_foul_pole, Update_foul_pole, Stop_foul_pole},
    {Start_scorebarup, Update_scorebarup, Stop_scorebarup},
    {Start_scorebardown, Update_scorebardown, Stop_scorebardown},
    {Start_scorebarappear, Update_scorebarappear, Stop_scorebarappear},
    {Start_round_passed, Update_round_passed, Stop_round_passed},
    {Start_wood_impact, Update_wood_impact, Stop_wood_impact},
    {Start_metal_impact, Update_metal_impact, Stop_metal_impact},
    {Start_chainlinkfence_impact, Update_chainlinkfence_impact, Stop_chainlinkfence_impact},
    {Start_numbersup, Update_numbersup, Stop_numbersup},
    {Start_numbersdown, Update_numbersdown, Stop_numbersdown},
    {Start_numbersred, Update_numbersred, Stop_numbersred},
    {Start_trampoline_impact, Update_trampoline_impact, Stop_trampoline_impact},
    {Start_lawnmower1, Update_lawnmower1, Stop_lawnmower1},
    {Start_lawnmower2, Update_lawnmower2, Stop_lawnmower2},
    {Start_lawnmower3, Update_lawnmower3, Stop_lawnmower3},
    {Start_reward_sfx, Update_reward_sfx, Stop_reward_sfx},
    {Start_ambience, Update_ambience, Stop_ambience},
    {Start_ball_hit_ground, Update_ball_hit_ground, Stop_ball_hit_ground},
    {Start_foul_pole_batmini, Update_foul_pole_batmini, Stop_foul_pole_batmini},
    {Start_foul_wall, Update_foul_wall, Stop_foul_wall},
    {Start_pitchcount, Update_pitchcount, Stop_pitchcount},
    {Start_zone, Update_zone, Stop_zone},
    {Start_foulball, Update_foulball, Stop_foulball},
    {Start_round_failed, Update_round_failed, Stop_round_failed},
    {Start_grid_hit, Update_grid_hit, Stop_grid_hit},
    {Start_blocks1_move, Update_blocks1_move, Stop_blocks1_move},
    {Start_blocks2_move, Update_blocks2_move, Stop_blocks2_move},
    {Start_wrong_pitch, Update_wrong_pitch, Stop_wrong_pitch},
    {Start_miss_grid, Update_miss_grid, Stop_miss_grid},
    {Start_checkpoint, Update_checkpoint, Stop_checkpoint},
    {Start_pitcher_throw, Update_pitcher_throw, Stop_pitcher_throw},
    {Start_crowd_ambience_pitchmini, Update_crowd_ambience_pitchmini,
     Stop_crowd_ambience_pitchmini},
    {Start_lowscoreIN, Update_lowscoreIN, Stop_lowscoreIN},
    {Start_hiscore, Update_hiscore, Stop_hiscore},
    {Start_randompen, Update_randompen, Stop_randompen},
    {Start_timerfive, Update_timerfive, Stop_timerfive},
    {Start_timer, Update_timer, Stop_timer},
    {Start_slide, Update_slide, Stop_slide},
    {Start_applause, Update_applause, Stop_applause},
    {Start_cheer, Update_cheer, Stop_cheer},
    {Start_cheerapls, Update_cheerapls, Stop_cheerapls},
    {Start_cheerapplsSHORT, Update_cheerapplsSHORT, Stop_cheerapplsSHORT},
    {Start_boo, Update_boo, Stop_boo},
    {Start_oh, Update_oh, Stop_oh},
    {Start_ohboos, Update_ohboos, Stop_ohboos},
    {Start_ohcheers, Update_ohcheers, Stop_ohcheers},
    {Start_ohappls, Update_ohappls, Stop_ohappls},
    {Start_angry, Update_angry, Stop_angry},
    {Start_anticipation, Update_anticipation, Stop_anticipation},
    {Start_full_count, Update_full_count, Stop_full_count},
    {Start_Umpire, Update_Umpire, Stop_Umpire},
    {Start_crowds, Update_crowds, Stop_crowds},
    {Start_crowd_reset, Update_crowd_reset, Stop_crowd_reset},
    {Start_excited_stay, Update_excited_stay, Stop_excited_stay},
    {Start_angry_stay, Update_angry_stay, Stop_angry_stay},
    {Start_speech, Update_speech, Stop_speech},
    {Start_broadcast_music, Update_broadcast_music, Stop_broadcast_music},
    {Start_game_start, Update_game_start, Stop_game_start},
    {Start_batter_dit, Update_batter_dit, Stop_batter_dit},
    {Start_batter_ditty_kill, Update_batter_ditty_kill, Stop_batter_ditty_kill},
    {Start_vendor_generic, Update_vendor_generic, Stop_vendor_generic},
    {Start_vendor_specific, Update_vendor_specific, Stop_vendor_specific},
    {Start_vendor_create_ballpark, Update_vendor_create_ballpark, Stop_vendor_create_ballpark},
    {Start_home_batter_ball_pos, Update_home_batter_ball_pos, Stop_home_batter_ball_pos},
    {Start_home_pitcher_ball_neg, Update_home_pitcher_ball_neg, Stop_home_pitcher_ball_neg},
    {Start_home_batter_walk, Update_home_batter_walk, Stop_home_batter_walk},
    {Start_road_batter_walk, Update_road_batter_walk, Stop_road_batter_walk},
    {Start_home_batter_looking_strikeout, Update_home_batter_looking_strikeout,
     Stop_home_batter_looking_strikeout},
    {Start_road_batter_looking_strikeout, Update_road_batter_looking_strikeout,
     Stop_road_batter_looking_strikeout},
    {Start_home_reached_base_specific, Update_home_reached_base_specific,
     Stop_home_reached_base_specific},
    {Start_home_batter_looking_strike, Update_home_batter_looking_strike,
     Stop_home_batter_looking_strike},
    {Start_end_of_game_neg_generic, Update_end_of_game_neg_generic, Stop_end_of_game_neg_generic},
    {Start_end_of_game_pos_generic, Update_end_of_game_pos_generic, Stop_end_of_game_pos_generic},
    {Start_fielding_error, Update_fielding_error, Stop_fielding_error},
    {Start_home_spectacular_catch, Update_home_spectacular_catch, Stop_home_spectacular_catch},
    {Start_home_spectacular_throw, Update_home_spectacular_throw, Stop_home_spectacular_throw},
    {Start_home_batter_bean, Update_home_batter_bean, Stop_home_batter_bean},
    {Start_road_batter_bean, Update_road_batter_bean, Stop_road_batter_bean},
    {Start_home_batter_general, Update_home_batter_general, Stop_home_batter_general},
    {Start_home_pitcher_general, Update_home_pitcher_general, Stop_home_pitcher_general},
    {Start_home_batter_specific, Update_home_batter_specific, Stop_home_batter_specific},
    {Start_home_homerun, Update_home_homerun, Stop_home_homerun},
    {Start_home_team_jeering, Update_home_team_jeering, Stop_home_team_jeering},
    {Start_home_reached_base_general, Update_home_reached_base_general,
     Stop_home_reached_base_general},
    {Start_home_batter_intentional_walk, Update_home_batter_intentional_walk,
     Stop_home_batter_intentional_walk},
    {Start_road_batter_intentional_walk, Update_road_batter_intentional_walk,
     Stop_road_batter_intentional_walk},
    {Start_road_player_injured, Update_road_player_injured, Stop_road_player_injured},
    {Start_road_batter_strikeout, Update_road_batter_strikeout, Stop_road_batter_strikeout},
    {Start_road_player_taunting_specific, Update_road_player_taunting_specific,
     Stop_road_player_taunting_specific},
    {Start_home_batter_nearly_bean, Update_home_batter_nearly_bean, Stop_home_batter_nearly_bean},
    {Start_road_batter_nearly_bean, Update_road_batter_nearly_bean, Stop_road_batter_nearly_bean},
    {Start_poor_runner, Update_poor_runner, Stop_poor_runner},
    {Start_poor_hitter, Update_poor_hitter, Stop_poor_hitter},
    {Start_poor_fielding, Update_poor_fielding, Stop_poor_fielding},
    {Start_poor_pitcher, Update_poor_pitcher, Stop_poor_pitcher},
    {Start_home_pitcher_specific, Update_home_pitcher_specific, Stop_home_pitcher_specific},
    {Start_home_batter_intentional_ball, Update_home_batter_intentional_ball,
     Stop_home_batter_intentional_ball},
    {Start_intentional_ball_generic, Update_intentional_ball_generic,
     Stop_intentional_ball_generic},
    {Start_home_run_scored, Update_home_run_scored, Stop_home_run_scored},
    {Start_road_run_scored, Update_road_run_scored, Stop_road_run_scored},
    {Start_road_player_general_out, Update_road_player_general_out, Stop_road_player_general_out},
    {Start_road_team_general_out, Update_road_team_general_out, Stop_road_team_general_out},
    {Start_home_attempt_steal, Update_home_attempt_steal, Stop_home_attempt_steal},
    {Start_road_attempt_steal, Update_road_attempt_steal, Stop_road_attempt_steal},
    {Start_home_batter_swinging_strike, Update_home_batter_swinging_strike,
     Stop_home_batter_swinging_strike},
    {Start_home_subbed_relief, Update_home_subbed_relief, Stop_home_subbed_relief},
    {Start_home_subbed_starter_neg, Update_home_subbed_starter_neg, Stop_home_subbed_starter_neg},
    {Start_home_subbed_starter, Update_home_subbed_starter, Stop_home_subbed_starter},
    {Start_road_subbed_relief, Update_road_subbed_relief, Stop_road_subbed_relief},
    {Start_road_subbed_starter, Update_road_subbed_starter, Stop_road_subbed_starter},
    {Start_throw_error, Update_throw_error, Stop_throw_error},
    {Start_home_plyr_ump_argue, Update_home_plyr_ump_argue, Stop_home_plyr_ump_argue},
    {Start_ump_bad_call_generic, Update_ump_bad_call_generic, Stop_ump_bad_call_generic},
    {Start_pitch_ump_bad_call, Update_pitch_ump_bad_call, Stop_pitch_ump_bad_call},
    {Start_road_plyr_ump_argue, Update_road_plyr_ump_argue, Stop_road_plyr_ump_argue},
    {Start_wild_pitch_road, Update_wild_pitch_road, Stop_wild_pitch_road},
    {Start_wild_pitch_home, Update_wild_pitch_home, Stop_wild_pitch_home},
    {Start_road_batter_looking_strike, Update_road_batter_looking_strike,
     Stop_road_batter_looking_strike},
    {Start_road_homerun, Update_road_homerun, Stop_road_homerun},
    {Start_home_player_injured, Update_home_player_injured, Stop_home_player_injured},
    {Start_road_batter_intentional_ball, Update_road_batter_intentional_ball,
     Stop_road_batter_intentional_ball},
    {Start_mound_visit_home_neg, Update_mound_visit_home_neg, Stop_mound_visit_home_neg},
    {Start_mound_visit_home_pos, Update_mound_visit_home_pos, Stop_mound_visit_home_pos},
    {Start_mound_visit_home_neutral, Update_mound_visit_home_neutral,
     Stop_mound_visit_home_neutral},
    {Start_mound_visit_road_neg, Update_mound_visit_road_neg, Stop_mound_visit_road_neg},
    {Start_mound_visit_road_pos, Update_mound_visit_road_pos, Stop_mound_visit_road_pos},
    {Start_mound_visit_road_neutral, Update_mound_visit_road_neutral,
     Stop_mound_visit_road_neutral},
    {Start_check_swing_home_pos, Update_check_swing_home_pos, Stop_check_swing_home_pos},
    {Start_check_swing_home_neg, Update_check_swing_home_neg, Stop_check_swing_home_neg},
    {Start_check_swing_road_pos, Update_check_swing_road_pos, Stop_check_swing_road_pos},
    {Start_check_swing_road_neg, Update_check_swing_road_neg, Stop_check_swing_road_neg},
    {Start_ejection_home, Update_ejection_home, Stop_ejection_home},
    {Start_ejection_road, Update_ejection_road, Stop_ejection_road},
    {Start_warning_home, Update_warning_home, Stop_warning_home},
    {Start_warning_road, Update_warning_road, Stop_warning_road},
    {Start_pickoff_attempt_homebatting, Update_pickoff_attempt_homebatting,
     Stop_pickoff_attempt_homebatting},
    {Start_pickoff_attempt_roadbatting, Update_pickoff_attempt_roadbatting,
     Stop_pickoff_attempt_roadbatting},
    {Start_doubleplay_homebatting, Update_doubleplay_homebatting, Stop_doubleplay_homebatting},
    {Start_doubleplay_roadbatting, Update_doubleplay_roadbatting, Stop_doubleplay_roadbatting},
};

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
            file = LoadResource(path, 0x400, 14, &length);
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
        cBackend* game = lbl_806192E0->mGames[0];
        if (mode == AUDIOMODE_FE) {
            gCrowdAttendanceLevel = CROWD_LEVEL_FULL;
        } else if (game) {
            gCrowdAttendanceLevel = GetCrowdLevel(game->mConditions->mAttendance, game->mConditions->mCapacity);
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
void SoundBankManager::StopEvent(int sound, int slot, int parm1, int parm2, int parm3, int parm4)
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
        mpInterfaces = LoadResource("AUDIO/AEMS/TPEVENTS.CSI", 0x400, 14, &interfacesLength);
        mpAems1Interfaces = LoadResource("AUDIO/AEMS/TPEVENTS.A1C", 0x400, 14, &aems1Length);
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
