#ifndef UNK_TPEVENTS_H
#define UNK_TPEVENTS_H

#include "csis/csis.h"

// The sound library's side of AUDIO/AEMS/TPEVENTS.CSI, the file that lists the game's sound events
// and volumes. Every event and volume has an id, which holds EA's name for it, and a handle that is
// found from the id once the file is loaded. The names are EA's, misspellings included; the Handle
// and Id endings and this file's name are ours.

// The sound events.
extern Csis::ClassHandle bat_hitHandle;
extern Csis::ClassHandle bat_swingHandle;
extern Csis::ClassHandle pitcher_throwHandle;
extern Csis::ClassHandle reg_throwHandle;
extern Csis::ClassHandle backcatcher_catch_pitchHandle;
extern Csis::ClassHandle collisionHandle;
extern Csis::ClassHandle reg_catchHandle;
extern Csis::ClassHandle ball_hit_stadium_wallHandle;
extern Csis::ClassHandle hit_by_pitchHandle;
extern Csis::ClassHandle helmet_hitHandle;
extern Csis::ClassHandle crowdsHandle;
extern Csis::ClassHandle crowd_resetHandle;
extern Csis::ClassHandle game_startHandle;
extern Csis::ClassHandle bat_buntHandle;
extern Csis::ClassHandle slideHandle;
extern Csis::ClassHandle ball_bounceHandle;
extern Csis::ClassHandle bat_dropHandle;
extern Csis::ClassHandle applauseHandle;
extern Csis::ClassHandle cheerHandle;
extern Csis::ClassHandle anticipationHandle;
extern Csis::ClassHandle booHandle;
extern Csis::ClassHandle ohHandle;
extern Csis::ClassHandle ohboosHandle;
extern Csis::ClassHandle angryHandle;
extern Csis::ClassHandle cheeraplsHandle;
extern Csis::ClassHandle ohapplsHandle;
extern Csis::ClassHandle ohcheersHandle;
extern Csis::ClassHandle cheerapplsSHORTHandle;
extern Csis::ClassHandle UmpireHandle;
extern Csis::ClassHandle bat_breakHandle;
extern Csis::ClassHandle hrd_musicHandle;
extern Csis::ClassHandle hrd_halfmileHandle;
extern Csis::ClassHandle hrd_first_levelHandle;
extern Csis::ClassHandle full_countHandle;
extern Csis::ClassHandle speechHandle;
extern Csis::ClassHandle broadcast_musicHandle;
extern Csis::ClassHandle batter_ditHandle;
extern Csis::ClassHandle batter_ditty_killHandle;
extern Csis::ClassHandle excited_stayHandle;
extern Csis::ClassHandle angry_stayHandle;
extern Csis::ClassHandle vendor_genericHandle;
extern Csis::ClassHandle vendor_specificHandle;
extern Csis::ClassHandle vendor_create_ballparkHandle;
extern Csis::ClassHandle home_batter_ball_posHandle;
extern Csis::ClassHandle home_pitcher_ball_negHandle;
extern Csis::ClassHandle home_batter_walkHandle;
extern Csis::ClassHandle road_batter_walkHandle;
extern Csis::ClassHandle home_batter_looking_strikeoutHandle;
extern Csis::ClassHandle road_batter_looking_strikeoutHandle;
extern Csis::ClassHandle home_reached_base_specificHandle;
extern Csis::ClassHandle home_batter_looking_strikeHandle;
extern Csis::ClassHandle road_batter_looking_strikeHandle;
extern Csis::ClassHandle end_of_game_neg_genericHandle;
extern Csis::ClassHandle end_of_game_pos_genericHandle;
extern Csis::ClassHandle fielding_errorHandle;
extern Csis::ClassHandle home_spectacular_catchHandle;
extern Csis::ClassHandle home_spectacular_throwHandle;
extern Csis::ClassHandle home_batter_beanHandle;
extern Csis::ClassHandle road_batter_beanHandle;
extern Csis::ClassHandle home_batter_generalHandle;
extern Csis::ClassHandle home_pitcher_generalHandle;
extern Csis::ClassHandle home_batter_specificHandle;
extern Csis::ClassHandle home_homerunHandle;
extern Csis::ClassHandle road_homerunHandle;
extern Csis::ClassHandle home_team_jeeringHandle;
extern Csis::ClassHandle home_reached_base_generalHandle;
extern Csis::ClassHandle home_batter_intentional_walkHandle;
extern Csis::ClassHandle road_batter_intentional_walkHandle;
extern Csis::ClassHandle road_player_injuredHandle;
extern Csis::ClassHandle home_player_injuredHandle;
extern Csis::ClassHandle road_batter_strikeoutHandle;
extern Csis::ClassHandle road_player_taunting_specificHandle;
extern Csis::ClassHandle home_batter_nearly_beanHandle;
extern Csis::ClassHandle road_batter_nearly_beanHandle;
extern Csis::ClassHandle poor_runnerHandle;
extern Csis::ClassHandle poor_hitterHandle;
extern Csis::ClassHandle poor_fieldingHandle;
extern Csis::ClassHandle poor_pitcherHandle;
extern Csis::ClassHandle home_pitcher_specificHandle;
extern Csis::ClassHandle home_batter_intentional_ballHandle;
extern Csis::ClassHandle road_batter_intentional_ballHandle;
extern Csis::ClassHandle intentional_ball_genericHandle;
extern Csis::ClassHandle home_run_scoredHandle;
extern Csis::ClassHandle road_run_scoredHandle;
extern Csis::ClassHandle road_player_general_outHandle;
extern Csis::ClassHandle road_team_general_outHandle;
extern Csis::ClassHandle home_attempt_stealHandle;
extern Csis::ClassHandle road_attempt_stealHandle;
extern Csis::ClassHandle home_batter_swinging_strikeHandle;
extern Csis::ClassHandle home_subbed_reliefHandle;
extern Csis::ClassHandle home_subbed_starter_negHandle;
extern Csis::ClassHandle home_subbed_starterHandle;
extern Csis::ClassHandle road_subbed_reliefHandle;
extern Csis::ClassHandle road_subbed_starterHandle;
extern Csis::ClassHandle throw_errorHandle;
extern Csis::ClassHandle home_plyr_ump_argueHandle;
extern Csis::ClassHandle ump_bad_call_genericHandle;
extern Csis::ClassHandle pitch_ump_bad_callHandle;
extern Csis::ClassHandle road_plyr_ump_argueHandle;
extern Csis::ClassHandle wild_pitch_roadHandle;
extern Csis::ClassHandle wild_pitch_homeHandle;
extern Csis::ClassHandle mound_visit_home_negHandle;
extern Csis::ClassHandle mound_visit_home_posHandle;
extern Csis::ClassHandle mound_visit_home_neutralHandle;
extern Csis::ClassHandle mound_visit_road_negHandle;
extern Csis::ClassHandle mound_visit_road_posHandle;
extern Csis::ClassHandle mound_visit_road_neutralHandle;
extern Csis::ClassHandle check_swing_home_posHandle;
extern Csis::ClassHandle check_swing_home_negHandle;
extern Csis::ClassHandle check_swing_road_posHandle;
extern Csis::ClassHandle check_swing_road_negHandle;
extern Csis::ClassHandle ejection_homeHandle;
extern Csis::ClassHandle ejection_roadHandle;
extern Csis::ClassHandle warning_homeHandle;
extern Csis::ClassHandle warning_roadHandle;
extern Csis::ClassHandle pickoff_attempt_homebattingHandle;
extern Csis::ClassHandle pickoff_attempt_roadbattingHandle;
extern Csis::ClassHandle doubleplay_homebattingHandle;
extern Csis::ClassHandle doubleplay_roadbattingHandle;
extern Csis::ClassHandle wood_impactHandle;
extern Csis::ClassHandle metal_impactHandle;
extern Csis::ClassHandle reward_sfxHandle;
extern Csis::ClassHandle chainlinkfence_impactHandle;
extern Csis::ClassHandle trampoline_impactHandle;
extern Csis::ClassHandle ball_hit_groundHandle;
extern Csis::ClassHandle lawnmower1Handle;
extern Csis::ClassHandle lawnmower2Handle;
extern Csis::ClassHandle lawnmower3Handle;
extern Csis::ClassHandle ambienceHandle;
extern Csis::ClassHandle numbersupHandle;
extern Csis::ClassHandle numbersdownHandle;
extern Csis::ClassHandle numbersredHandle;
extern Csis::ClassHandle round_passedHandle;
extern Csis::ClassHandle round_failedHandle;
extern Csis::ClassHandle pitchcountHandle;
extern Csis::ClassHandle zoneHandle;
extern Csis::ClassHandle foulballHandle;
extern Csis::ClassHandle foul_poleHandle;
extern Csis::ClassHandle foul_wallHandle;
extern Csis::ClassHandle scorebarappearHandle;
extern Csis::ClassHandle scorebarupHandle;
extern Csis::ClassHandle scorebardownHandle;
extern Csis::ClassHandle grid_hitHandle;
extern Csis::ClassHandle lowscoreINHandle;
extern Csis::ClassHandle hiscoreHandle;
extern Csis::ClassHandle blocks1_moveHandle;
extern Csis::ClassHandle blocks2_moveHandle;
extern Csis::ClassHandle wrong_pitchHandle;
extern Csis::ClassHandle miss_gridHandle;
extern Csis::ClassHandle timerHandle;
extern Csis::ClassHandle timerfiveHandle;
extern Csis::ClassHandle checkpointHandle;
extern Csis::ClassHandle crowd_ambience_pitchminiHandle;
extern Csis::ClassHandle randompenHandle;

extern Csis::InterfaceId bat_hitId;
extern Csis::InterfaceId bat_swingId;
extern Csis::InterfaceId pitcher_throwId;
extern Csis::InterfaceId reg_throwId;
extern Csis::InterfaceId backcatcher_catch_pitchId;
extern Csis::InterfaceId collisionId;
extern Csis::InterfaceId reg_catchId;
extern Csis::InterfaceId ball_hit_stadium_wallId;
extern Csis::InterfaceId hit_by_pitchId;
extern Csis::InterfaceId helmet_hitId;
extern Csis::InterfaceId crowdsId;
extern Csis::InterfaceId crowd_resetId;
extern Csis::InterfaceId game_startId;
extern Csis::InterfaceId bat_buntId;
extern Csis::InterfaceId slideId;
extern Csis::InterfaceId ball_bounceId;
extern Csis::InterfaceId bat_dropId;
extern Csis::InterfaceId applauseId;
extern Csis::InterfaceId cheerId;
extern Csis::InterfaceId anticipationId;
extern Csis::InterfaceId booId;
extern Csis::InterfaceId ohId;
extern Csis::InterfaceId ohboosId;
extern Csis::InterfaceId angryId;
extern Csis::InterfaceId cheeraplsId;
extern Csis::InterfaceId ohapplsId;
extern Csis::InterfaceId ohcheersId;
extern Csis::InterfaceId cheerapplsSHORTId;
extern Csis::InterfaceId UmpireId;
extern Csis::InterfaceId bat_breakId;
extern Csis::InterfaceId hrd_musicId;
extern Csis::InterfaceId hrd_halfmileId;
extern Csis::InterfaceId hrd_first_levelId;
extern Csis::InterfaceId full_countId;
extern Csis::InterfaceId speechId;
extern Csis::InterfaceId broadcast_musicId;
extern Csis::InterfaceId batter_ditId;
extern Csis::InterfaceId batter_ditty_killId;
extern Csis::InterfaceId excited_stayId;
extern Csis::InterfaceId angry_stayId;
extern Csis::InterfaceId vendor_genericId;
extern Csis::InterfaceId vendor_specificId;
extern Csis::InterfaceId vendor_create_ballparkId;
extern Csis::InterfaceId home_batter_ball_posId;
extern Csis::InterfaceId home_pitcher_ball_negId;
extern Csis::InterfaceId home_batter_walkId;
extern Csis::InterfaceId road_batter_walkId;
extern Csis::InterfaceId home_batter_looking_strikeoutId;
extern Csis::InterfaceId road_batter_looking_strikeoutId;
extern Csis::InterfaceId home_reached_base_specificId;
extern Csis::InterfaceId home_batter_looking_strikeId;
extern Csis::InterfaceId road_batter_looking_strikeId;
extern Csis::InterfaceId end_of_game_neg_genericId;
extern Csis::InterfaceId end_of_game_pos_genericId;
extern Csis::InterfaceId fielding_errorId;
extern Csis::InterfaceId home_spectacular_catchId;
extern Csis::InterfaceId home_spectacular_throwId;
extern Csis::InterfaceId home_batter_beanId;
extern Csis::InterfaceId road_batter_beanId;
extern Csis::InterfaceId home_batter_generalId;
extern Csis::InterfaceId home_pitcher_generalId;
extern Csis::InterfaceId home_batter_specificId;
extern Csis::InterfaceId home_homerunId;
extern Csis::InterfaceId road_homerunId;
extern Csis::InterfaceId home_team_jeeringId;
extern Csis::InterfaceId home_reached_base_generalId;
extern Csis::InterfaceId home_batter_intentional_walkId;
extern Csis::InterfaceId road_batter_intentional_walkId;
extern Csis::InterfaceId road_player_injuredId;
extern Csis::InterfaceId home_player_injuredId;
extern Csis::InterfaceId road_batter_strikeoutId;
extern Csis::InterfaceId road_player_taunting_specificId;
extern Csis::InterfaceId home_batter_nearly_beanId;
extern Csis::InterfaceId road_batter_nearly_beanId;
extern Csis::InterfaceId poor_runnerId;
extern Csis::InterfaceId poor_hitterId;
extern Csis::InterfaceId poor_fieldingId;
extern Csis::InterfaceId poor_pitcherId;
extern Csis::InterfaceId home_pitcher_specificId;
extern Csis::InterfaceId home_batter_intentional_ballId;
extern Csis::InterfaceId road_batter_intentional_ballId;
extern Csis::InterfaceId intentional_ball_genericId;
extern Csis::InterfaceId home_run_scoredId;
extern Csis::InterfaceId road_run_scoredId;
extern Csis::InterfaceId road_player_general_outId;
extern Csis::InterfaceId road_team_general_outId;
extern Csis::InterfaceId home_attempt_stealId;
extern Csis::InterfaceId road_attempt_stealId;
extern Csis::InterfaceId home_batter_swinging_strikeId;
extern Csis::InterfaceId home_subbed_reliefId;
extern Csis::InterfaceId home_subbed_starter_negId;
extern Csis::InterfaceId home_subbed_starterId;
extern Csis::InterfaceId road_subbed_reliefId;
extern Csis::InterfaceId road_subbed_starterId;
extern Csis::InterfaceId throw_errorId;
extern Csis::InterfaceId home_plyr_ump_argueId;
extern Csis::InterfaceId ump_bad_call_genericId;
extern Csis::InterfaceId pitch_ump_bad_callId;
extern Csis::InterfaceId road_plyr_ump_argueId;
extern Csis::InterfaceId wild_pitch_roadId;
extern Csis::InterfaceId wild_pitch_homeId;
extern Csis::InterfaceId mound_visit_home_negId;
extern Csis::InterfaceId mound_visit_home_posId;
extern Csis::InterfaceId mound_visit_home_neutralId;
extern Csis::InterfaceId mound_visit_road_negId;
extern Csis::InterfaceId mound_visit_road_posId;
extern Csis::InterfaceId mound_visit_road_neutralId;
extern Csis::InterfaceId check_swing_home_posId;
extern Csis::InterfaceId check_swing_home_negId;
extern Csis::InterfaceId check_swing_road_posId;
extern Csis::InterfaceId check_swing_road_negId;
extern Csis::InterfaceId ejection_homeId;
extern Csis::InterfaceId ejection_roadId;
extern Csis::InterfaceId warning_homeId;
extern Csis::InterfaceId warning_roadId;
extern Csis::InterfaceId pickoff_attempt_homebattingId;
extern Csis::InterfaceId pickoff_attempt_roadbattingId;
extern Csis::InterfaceId doubleplay_homebattingId;
extern Csis::InterfaceId doubleplay_roadbattingId;
extern Csis::InterfaceId wood_impactId;
extern Csis::InterfaceId metal_impactId;
extern Csis::InterfaceId reward_sfxId;
extern Csis::InterfaceId chainlinkfence_impactId;
extern Csis::InterfaceId trampoline_impactId;
extern Csis::InterfaceId ball_hit_groundId;
extern Csis::InterfaceId lawnmower1Id;
extern Csis::InterfaceId lawnmower2Id;
extern Csis::InterfaceId lawnmower3Id;
extern Csis::InterfaceId ambienceId;
extern Csis::InterfaceId numbersupId;
extern Csis::InterfaceId numbersdownId;
extern Csis::InterfaceId numbersredId;
extern Csis::InterfaceId round_passedId;
extern Csis::InterfaceId round_failedId;
extern Csis::InterfaceId pitchcountId;
extern Csis::InterfaceId zoneId;
extern Csis::InterfaceId foulballId;
extern Csis::InterfaceId foul_poleId;
extern Csis::InterfaceId foul_wallId;
extern Csis::InterfaceId scorebarappearId;
extern Csis::InterfaceId scorebarupId;
extern Csis::InterfaceId scorebardownId;
extern Csis::InterfaceId grid_hitId;
extern Csis::InterfaceId lowscoreINId;
extern Csis::InterfaceId hiscoreId;
extern Csis::InterfaceId blocks1_moveId;
extern Csis::InterfaceId blocks2_moveId;
extern Csis::InterfaceId wrong_pitchId;
extern Csis::InterfaceId miss_gridId;
extern Csis::InterfaceId timerId;
extern Csis::InterfaceId timerfiveId;
extern Csis::InterfaceId checkpointId;
extern Csis::InterfaceId crowd_ambience_pitchminiId;
extern Csis::InterfaceId randompenId;

// The volumes, from 0 to 32767.
extern Csis::GlobalVariableHandle gMasterVolHandle;
extern Csis::GlobalVariableHandle gAEMSmaxVolHandle;
extern Csis::GlobalVariableHandle gPitcher_throw_VolHandle;
extern Csis::GlobalVariableHandle gBackcatcher_catch_VolHandle;
extern Csis::GlobalVariableHandle gCollision_VolHandle;
extern Csis::GlobalVariableHandle gBall_hit_wall_VolHandle;
extern Csis::GlobalVariableHandle gBat_hit_VolHandle;
extern Csis::GlobalVariableHandle gBat_swing_VolHandle;
extern Csis::GlobalVariableHandle gReg_catch_VolHandle;
extern Csis::GlobalVariableHandle gReg_throw_VolHandle;
extern Csis::GlobalVariableHandle gPitchWhoosh_VolHandle;
extern Csis::GlobalVariableHandle gCRWD_ram_VolHandle;
extern Csis::GlobalVariableHandle gCRWD_histream_VolHandle;
extern Csis::GlobalVariableHandle gCRWD_lowstream_VolHandle;
extern Csis::GlobalVariableHandle gCRWD_reacts_gen_VolHandle;
extern Csis::GlobalVariableHandle gBat_bunt_VolHandle;
extern Csis::GlobalVariableHandle gSlide_VolHandle;
extern Csis::GlobalVariableHandle gBall_bounce_VolHandle;
extern Csis::GlobalVariableHandle gBat_drop_VolHandle;
extern Csis::GlobalVariableHandle gApplause_VolHandle;
extern Csis::GlobalVariableHandle gCheer_VolHandle;
extern Csis::GlobalVariableHandle gAnticipation_VolHandle;
extern Csis::GlobalVariableHandle gIntensityHandle;
extern Csis::GlobalVariableHandle gTensionHandle;
extern Csis::GlobalVariableHandle gTension_VolHandle;
extern Csis::GlobalVariableHandle gBoo_VolHandle;
extern Csis::GlobalVariableHandle gOh_VolHandle;
extern Csis::GlobalVariableHandle gOhBoo_VolHandle;
extern Csis::GlobalVariableHandle gBooFOLLOWOH_VolHandle;
extern Csis::GlobalVariableHandle gCheerApls_VolHandle;
extern Csis::GlobalVariableHandle gAplsFOLLOWCHEER_VolHandle;
extern Csis::GlobalVariableHandle gOhApplause_VolHandle;
extern Csis::GlobalVariableHandle gAplsFOLLOWOH_VolHandle;
extern Csis::GlobalVariableHandle gOhCheer_VolHandle;
extern Csis::GlobalVariableHandle gCheerFOLLOWOH_VolHandle;
extern Csis::GlobalVariableHandle gCheerapplsSHORT_VolHandle;
extern Csis::GlobalVariableHandle gApplsSHORTFOLLOWcheer_VolHandle;
extern Csis::GlobalVariableHandle gHit_by_pitch_VolHandle;
extern Csis::GlobalVariableHandle gHelmetHit_VolHandle;
extern Csis::GlobalVariableHandle gUmpire_VolHandle;
extern Csis::GlobalVariableHandle gBat_break_VolHandle;
extern Csis::GlobalVariableHandle gHRD_music_VolHandle;
extern Csis::GlobalVariableHandle gFull_Count_VolHandle;
extern Csis::GlobalVariableHandle gIntensityThresholdHandle;
extern Csis::GlobalVariableHandle gTensionThresholdHandle;
extern Csis::GlobalVariableHandle gBatterDitty_VolHandle;
extern Csis::GlobalVariableHandle gVendor_VolHandle;
extern Csis::GlobalVariableHandle gHeckle_VolHandle;
extern Csis::GlobalVariableHandle gIntro_inningtrans_crowd_VolHandle;
extern Csis::GlobalVariableHandle gCrowdstream_on_or_offHandle;
extern Csis::GlobalVariableHandle gMetalImpact_VolHandle;
extern Csis::GlobalVariableHandle gRewardSfx_VolHandle;
extern Csis::GlobalVariableHandle gWoodImpact_VolHandle;
extern Csis::GlobalVariableHandle gTrampolineImpact_VolHandle;
extern Csis::GlobalVariableHandle gBallHitGround_VolHandle;
extern Csis::GlobalVariableHandle gLawnmower1_VolHandle;
extern Csis::GlobalVariableHandle gLawnmower2_VolHandle;
extern Csis::GlobalVariableHandle gLawnmower3_VolHandle;
extern Csis::GlobalVariableHandle gAmbience_VolHandle;
extern Csis::GlobalVariableHandle gRandomAmb_VolHandle;
extern Csis::GlobalVariableHandle gChainlinkfence_VolHandle;
extern Csis::GlobalVariableHandle gNumbersup_VolHandle;
extern Csis::GlobalVariableHandle gNumbersdown_VolHandle;
extern Csis::GlobalVariableHandle gNumbersred_VolHandle;
extern Csis::GlobalVariableHandle gRoundPassed_VolHandle;
extern Csis::GlobalVariableHandle gRoundFailed_VolHandle;
extern Csis::GlobalVariableHandle gFoulBall_VolHandle;
extern Csis::GlobalVariableHandle gFoulPole_VolHandle;
extern Csis::GlobalVariableHandle gFoulWall_VolHandle;
extern Csis::GlobalVariableHandle gScoreBar_VolHandle;
extern Csis::GlobalVariableHandle gPitchCount_VolHandle;
extern Csis::GlobalVariableHandle gZone_VolHandle;
extern Csis::GlobalVariableHandle gGridHit_VolHandle;
extern Csis::GlobalVariableHandle gBlocks1move_VolHandle;
extern Csis::GlobalVariableHandle gBlocks2move_VolHandle;
extern Csis::GlobalVariableHandle gWrongPitch_VolHandle;
extern Csis::GlobalVariableHandle gMissGrid_VolHandle;
extern Csis::GlobalVariableHandle gTimer_VolHandle;
extern Csis::GlobalVariableHandle gCheckpoint_VolHandle;
extern Csis::GlobalVariableHandle gCrwdAmbPtchMINI_VolHandle;
extern Csis::GlobalVariableHandle gLowscoreIN_VolHandle;
extern Csis::GlobalVariableHandle gLowscoreOUT_VolHandle;
extern Csis::GlobalVariableHandle gScorebarappear_VolHandle;
extern Csis::GlobalVariableHandle gHiscore_VolHandle;
extern Csis::GlobalVariableHandle gTimerfive_VolHandle;
extern Csis::GlobalVariableHandle gRandomPen_VolHandle;

extern Csis::InterfaceId gMasterVolId;
extern Csis::InterfaceId gAEMSmaxVolId;
extern Csis::InterfaceId gPitcher_throw_VolId;
extern Csis::InterfaceId gBackcatcher_catch_VolId;
extern Csis::InterfaceId gCollision_VolId;
extern Csis::InterfaceId gBall_hit_wall_VolId;
extern Csis::InterfaceId gBat_hit_VolId;
extern Csis::InterfaceId gBat_swing_VolId;
extern Csis::InterfaceId gReg_catch_VolId;
extern Csis::InterfaceId gReg_throw_VolId;
extern Csis::InterfaceId gPitchWhoosh_VolId;
extern Csis::InterfaceId gCRWD_ram_VolId;
extern Csis::InterfaceId gCRWD_histream_VolId;
extern Csis::InterfaceId gCRWD_lowstream_VolId;
extern Csis::InterfaceId gCRWD_reacts_gen_VolId;
extern Csis::InterfaceId gBat_bunt_VolId;
extern Csis::InterfaceId gSlide_VolId;
extern Csis::InterfaceId gBall_bounce_VolId;
extern Csis::InterfaceId gBat_drop_VolId;
extern Csis::InterfaceId gApplause_VolId;
extern Csis::InterfaceId gCheer_VolId;
extern Csis::InterfaceId gAnticipation_VolId;
extern Csis::InterfaceId gIntensityId;
extern Csis::InterfaceId gTensionId;
extern Csis::InterfaceId gTension_VolId;
extern Csis::InterfaceId gBoo_VolId;
extern Csis::InterfaceId gOh_VolId;
extern Csis::InterfaceId gOhBoo_VolId;
extern Csis::InterfaceId gBooFOLLOWOH_VolId;
extern Csis::InterfaceId gCheerApls_VolId;
extern Csis::InterfaceId gAplsFOLLOWCHEER_VolId;
extern Csis::InterfaceId gOhApplause_VolId;
extern Csis::InterfaceId gAplsFOLLOWOH_VolId;
extern Csis::InterfaceId gOhCheer_VolId;
extern Csis::InterfaceId gCheerFOLLOWOH_VolId;
extern Csis::InterfaceId gCheerapplsSHORT_VolId;
extern Csis::InterfaceId gApplsSHORTFOLLOWcheer_VolId;
extern Csis::InterfaceId gHit_by_pitch_VolId;
extern Csis::InterfaceId gHelmetHit_VolId;
extern Csis::InterfaceId gUmpire_VolId;
extern Csis::InterfaceId gBat_break_VolId;
extern Csis::InterfaceId gHRD_music_VolId;
extern Csis::InterfaceId gFull_Count_VolId;
extern Csis::InterfaceId gIntensityThresholdId;
extern Csis::InterfaceId gTensionThresholdId;
extern Csis::InterfaceId gBatterDitty_VolId;
extern Csis::InterfaceId gVendor_VolId;
extern Csis::InterfaceId gHeckle_VolId;
extern Csis::InterfaceId gIntro_inningtrans_crowd_VolId;
extern Csis::InterfaceId gCrowdstream_on_or_offId;
extern Csis::InterfaceId gMetalImpact_VolId;
extern Csis::InterfaceId gRewardSfx_VolId;
extern Csis::InterfaceId gWoodImpact_VolId;
extern Csis::InterfaceId gTrampolineImpact_VolId;
extern Csis::InterfaceId gBallHitGround_VolId;
extern Csis::InterfaceId gLawnmower1_VolId;
extern Csis::InterfaceId gLawnmower2_VolId;
extern Csis::InterfaceId gLawnmower3_VolId;
extern Csis::InterfaceId gAmbience_VolId;
extern Csis::InterfaceId gRandomAmb_VolId;
extern Csis::InterfaceId gChainlinkfence_VolId;
extern Csis::InterfaceId gNumbersup_VolId;
extern Csis::InterfaceId gNumbersdown_VolId;
extern Csis::InterfaceId gNumbersred_VolId;
extern Csis::InterfaceId gRoundPassed_VolId;
extern Csis::InterfaceId gRoundFailed_VolId;
extern Csis::InterfaceId gFoulBall_VolId;
extern Csis::InterfaceId gFoulPole_VolId;
extern Csis::InterfaceId gFoulWall_VolId;
extern Csis::InterfaceId gScoreBar_VolId;
extern Csis::InterfaceId gPitchCount_VolId;
extern Csis::InterfaceId gZone_VolId;
extern Csis::InterfaceId gGridHit_VolId;
extern Csis::InterfaceId gBlocks1move_VolId;
extern Csis::InterfaceId gBlocks2move_VolId;
extern Csis::InterfaceId gWrongPitch_VolId;
extern Csis::InterfaceId gMissGrid_VolId;
extern Csis::InterfaceId gTimer_VolId;
extern Csis::InterfaceId gCheckpoint_VolId;
extern Csis::InterfaceId gCrwdAmbPtchMINI_VolId;
extern Csis::InterfaceId gLowscoreIN_VolId;
extern Csis::InterfaceId gLowscoreOUT_VolId;
extern Csis::InterfaceId gScorebarappear_VolId;
extern Csis::InterfaceId gHiscore_VolId;
extern Csis::InterfaceId gTimerfive_VolId;
extern Csis::InterfaceId gRandomPen_VolId;

// Each of these sets one volume, held to the range the library takes.
static inline Csis::Result Set_gMasterVol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gMasterVolHandle, &value);
}

static inline Csis::Result Set_gAEMSmaxVol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gAEMSmaxVolHandle, &value);
}

static inline Csis::Result Set_gPitcher_throw_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gPitcher_throw_VolHandle, &value);
}

static inline Csis::Result Set_gBackcatcher_catch_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBackcatcher_catch_VolHandle, &value);
}

static inline Csis::Result Set_gCollision_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCollision_VolHandle, &value);
}

static inline Csis::Result Set_gBall_hit_wall_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBall_hit_wall_VolHandle, &value);
}

static inline Csis::Result Set_gBat_hit_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBat_hit_VolHandle, &value);
}

static inline Csis::Result Set_gBat_swing_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBat_swing_VolHandle, &value);
}

static inline Csis::Result Set_gReg_catch_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gReg_catch_VolHandle, &value);
}

static inline Csis::Result Set_gReg_throw_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gReg_throw_VolHandle, &value);
}

static inline Csis::Result Set_gPitchWhoosh_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gPitchWhoosh_VolHandle, &value);
}

static inline Csis::Result Set_gCRWD_ram_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCRWD_ram_VolHandle, &value);
}

static inline Csis::Result Set_gCRWD_histream_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCRWD_histream_VolHandle, &value);
}

static inline Csis::Result Set_gCRWD_lowstream_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCRWD_lowstream_VolHandle, &value);
}

static inline Csis::Result Set_gCRWD_reacts_gen_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCRWD_reacts_gen_VolHandle, &value);
}

static inline Csis::Result Set_gBat_bunt_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBat_bunt_VolHandle, &value);
}

static inline Csis::Result Set_gSlide_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gSlide_VolHandle, &value);
}

static inline Csis::Result Set_gBall_bounce_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBall_bounce_VolHandle, &value);
}

static inline Csis::Result Set_gBat_drop_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBat_drop_VolHandle, &value);
}

static inline Csis::Result Set_gApplause_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gApplause_VolHandle, &value);
}

static inline Csis::Result Set_gCheer_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCheer_VolHandle, &value);
}

static inline Csis::Result Set_gAnticipation_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gAnticipation_VolHandle, &value);
}

static inline Csis::Result Set_gIntensity(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gIntensityHandle, &value);
}

static inline Csis::Result Set_gTension(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTensionHandle, &value);
}

static inline Csis::Result Set_gTension_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTension_VolHandle, &value);
}

static inline Csis::Result Set_gBoo_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBoo_VolHandle, &value);
}

static inline Csis::Result Set_gOh_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gOh_VolHandle, &value);
}

static inline Csis::Result Set_gOhBoo_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gOhBoo_VolHandle, &value);
}

static inline Csis::Result Set_gBooFOLLOWOH_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBooFOLLOWOH_VolHandle, &value);
}

static inline Csis::Result Set_gCheerApls_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCheerApls_VolHandle, &value);
}

static inline Csis::Result Set_gAplsFOLLOWCHEER_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gAplsFOLLOWCHEER_VolHandle, &value);
}

static inline Csis::Result Set_gOhApplause_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gOhApplause_VolHandle, &value);
}

static inline Csis::Result Set_gAplsFOLLOWOH_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gAplsFOLLOWOH_VolHandle, &value);
}

static inline Csis::Result Set_gOhCheer_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gOhCheer_VolHandle, &value);
}

static inline Csis::Result Set_gCheerFOLLOWOH_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCheerFOLLOWOH_VolHandle, &value);
}

static inline Csis::Result Set_gCheerapplsSHORT_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCheerapplsSHORT_VolHandle, &value);
}

static inline Csis::Result Set_gApplsSHORTFOLLOWcheer_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gApplsSHORTFOLLOWcheer_VolHandle, &value);
}

static inline Csis::Result Set_gHit_by_pitch_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gHit_by_pitch_VolHandle, &value);
}

static inline Csis::Result Set_gHelmetHit_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gHelmetHit_VolHandle, &value);
}

static inline Csis::Result Set_gUmpire_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gUmpire_VolHandle, &value);
}

static inline Csis::Result Set_gBat_break_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBat_break_VolHandle, &value);
}

static inline Csis::Result Set_gHRD_music_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gHRD_music_VolHandle, &value);
}

static inline Csis::Result Set_gFull_Count_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gFull_Count_VolHandle, &value);
}

static inline Csis::Result Set_gIntensityThreshold(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gIntensityThresholdHandle, &value);
}

static inline Csis::Result Set_gTensionThreshold(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTensionThresholdHandle, &value);
}

static inline Csis::Result Set_gBatterDitty_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBatterDitty_VolHandle, &value);
}

static inline Csis::Result Set_gVendor_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gVendor_VolHandle, &value);
}

static inline Csis::Result Set_gHeckle_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gHeckle_VolHandle, &value);
}

static inline Csis::Result Set_gIntro_inningtrans_crowd_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gIntro_inningtrans_crowd_VolHandle, &value);
}

static inline Csis::Result Set_gCrowdstream_on_or_off(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCrowdstream_on_or_offHandle, &value);
}

static inline Csis::Result Set_gMetalImpact_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gMetalImpact_VolHandle, &value);
}

static inline Csis::Result Set_gRewardSfx_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gRewardSfx_VolHandle, &value);
}

static inline Csis::Result Set_gWoodImpact_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gWoodImpact_VolHandle, &value);
}

static inline Csis::Result Set_gTrampolineImpact_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTrampolineImpact_VolHandle, &value);
}

static inline Csis::Result Set_gBallHitGround_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBallHitGround_VolHandle, &value);
}

static inline Csis::Result Set_gLawnmower1_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gLawnmower1_VolHandle, &value);
}

static inline Csis::Result Set_gLawnmower2_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gLawnmower2_VolHandle, &value);
}

static inline Csis::Result Set_gLawnmower3_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gLawnmower3_VolHandle, &value);
}

static inline Csis::Result Set_gAmbience_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gAmbience_VolHandle, &value);
}

static inline Csis::Result Set_gRandomAmb_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gRandomAmb_VolHandle, &value);
}

static inline Csis::Result Set_gChainlinkfence_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gChainlinkfence_VolHandle, &value);
}

static inline Csis::Result Set_gNumbersup_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gNumbersup_VolHandle, &value);
}

static inline Csis::Result Set_gNumbersdown_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gNumbersdown_VolHandle, &value);
}

static inline Csis::Result Set_gNumbersred_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gNumbersred_VolHandle, &value);
}

static inline Csis::Result Set_gRoundPassed_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gRoundPassed_VolHandle, &value);
}

static inline Csis::Result Set_gRoundFailed_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gRoundFailed_VolHandle, &value);
}

static inline Csis::Result Set_gFoulBall_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gFoulBall_VolHandle, &value);
}

static inline Csis::Result Set_gFoulPole_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gFoulPole_VolHandle, &value);
}

static inline Csis::Result Set_gFoulWall_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gFoulWall_VolHandle, &value);
}

static inline Csis::Result Set_gScoreBar_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gScoreBar_VolHandle, &value);
}

static inline Csis::Result Set_gPitchCount_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gPitchCount_VolHandle, &value);
}

static inline Csis::Result Set_gZone_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gZone_VolHandle, &value);
}

static inline Csis::Result Set_gGridHit_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gGridHit_VolHandle, &value);
}

static inline Csis::Result Set_gBlocks1move_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBlocks1move_VolHandle, &value);
}

static inline Csis::Result Set_gBlocks2move_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gBlocks2move_VolHandle, &value);
}

static inline Csis::Result Set_gWrongPitch_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gWrongPitch_VolHandle, &value);
}

static inline Csis::Result Set_gMissGrid_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gMissGrid_VolHandle, &value);
}

static inline Csis::Result Set_gTimer_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTimer_VolHandle, &value);
}

static inline Csis::Result Set_gCheckpoint_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCheckpoint_VolHandle, &value);
}

static inline Csis::Result Set_gCrwdAmbPtchMINI_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gCrwdAmbPtchMINI_VolHandle, &value);
}

static inline Csis::Result Set_gLowscoreIN_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gLowscoreIN_VolHandle, &value);
}

static inline Csis::Result Set_gLowscoreOUT_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gLowscoreOUT_VolHandle, &value);
}

static inline Csis::Result Set_gScorebarappear_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gScorebarappear_VolHandle, &value);
}

static inline Csis::Result Set_gHiscore_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gHiscore_VolHandle, &value);
}

static inline Csis::Result Set_gTimerfive_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gTimerfive_VolHandle, &value);
}

static inline Csis::Result Set_gRandomPen_Vol(int value)
{
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    return Csis::GlobalVariable::Set(&gRandomPen_VolHandle, &value);
}

// Finds the handle of every event and volume.
static inline void FindTpeventsHandles()
{
    bat_hitHandle.Set(&bat_hitId);
    bat_swingHandle.Set(&bat_swingId);
    pitcher_throwHandle.Set(&pitcher_throwId);
    reg_throwHandle.Set(&reg_throwId);
    backcatcher_catch_pitchHandle.Set(&backcatcher_catch_pitchId);
    collisionHandle.Set(&collisionId);
    reg_catchHandle.Set(&reg_catchId);
    ball_hit_stadium_wallHandle.Set(&ball_hit_stadium_wallId);
    hit_by_pitchHandle.Set(&hit_by_pitchId);
    helmet_hitHandle.Set(&helmet_hitId);
    crowdsHandle.Set(&crowdsId);
    crowd_resetHandle.Set(&crowd_resetId);
    game_startHandle.Set(&game_startId);
    bat_buntHandle.Set(&bat_buntId);
    slideHandle.Set(&slideId);
    ball_bounceHandle.Set(&ball_bounceId);
    bat_dropHandle.Set(&bat_dropId);
    applauseHandle.Set(&applauseId);
    cheerHandle.Set(&cheerId);
    anticipationHandle.Set(&anticipationId);
    booHandle.Set(&booId);
    ohHandle.Set(&ohId);
    ohboosHandle.Set(&ohboosId);
    angryHandle.Set(&angryId);
    cheeraplsHandle.Set(&cheeraplsId);
    ohapplsHandle.Set(&ohapplsId);
    ohcheersHandle.Set(&ohcheersId);
    cheerapplsSHORTHandle.Set(&cheerapplsSHORTId);
    UmpireHandle.Set(&UmpireId);
    bat_breakHandle.Set(&bat_breakId);
    hrd_musicHandle.Set(&hrd_musicId);
    hrd_halfmileHandle.Set(&hrd_halfmileId);
    hrd_first_levelHandle.Set(&hrd_first_levelId);
    full_countHandle.Set(&full_countId);
    speechHandle.Set(&speechId);
    broadcast_musicHandle.Set(&broadcast_musicId);
    batter_ditHandle.Set(&batter_ditId);
    batter_ditty_killHandle.Set(&batter_ditty_killId);
    excited_stayHandle.Set(&excited_stayId);
    angry_stayHandle.Set(&angry_stayId);
    vendor_genericHandle.Set(&vendor_genericId);
    vendor_specificHandle.Set(&vendor_specificId);
    vendor_create_ballparkHandle.Set(&vendor_create_ballparkId);
    home_batter_ball_posHandle.Set(&home_batter_ball_posId);
    home_pitcher_ball_negHandle.Set(&home_pitcher_ball_negId);
    home_batter_walkHandle.Set(&home_batter_walkId);
    road_batter_walkHandle.Set(&road_batter_walkId);
    home_batter_looking_strikeoutHandle.Set(&home_batter_looking_strikeoutId);
    road_batter_looking_strikeoutHandle.Set(&road_batter_looking_strikeoutId);
    home_reached_base_specificHandle.Set(&home_reached_base_specificId);
    home_batter_looking_strikeHandle.Set(&home_batter_looking_strikeId);
    road_batter_looking_strikeHandle.Set(&road_batter_looking_strikeId);
    end_of_game_neg_genericHandle.Set(&end_of_game_neg_genericId);
    end_of_game_pos_genericHandle.Set(&end_of_game_pos_genericId);
    fielding_errorHandle.Set(&fielding_errorId);
    home_spectacular_catchHandle.Set(&home_spectacular_catchId);
    home_spectacular_throwHandle.Set(&home_spectacular_throwId);
    home_batter_beanHandle.Set(&home_batter_beanId);
    road_batter_beanHandle.Set(&road_batter_beanId);
    home_batter_generalHandle.Set(&home_batter_generalId);
    home_pitcher_generalHandle.Set(&home_pitcher_generalId);
    home_batter_specificHandle.Set(&home_batter_specificId);
    home_homerunHandle.Set(&home_homerunId);
    road_homerunHandle.Set(&road_homerunId);
    home_team_jeeringHandle.Set(&home_team_jeeringId);
    home_reached_base_generalHandle.Set(&home_reached_base_generalId);
    home_batter_intentional_walkHandle.Set(&home_batter_intentional_walkId);
    road_batter_intentional_walkHandle.Set(&road_batter_intentional_walkId);
    road_player_injuredHandle.Set(&road_player_injuredId);
    home_player_injuredHandle.Set(&home_player_injuredId);
    road_batter_strikeoutHandle.Set(&road_batter_strikeoutId);
    road_player_taunting_specificHandle.Set(&road_player_taunting_specificId);
    home_batter_nearly_beanHandle.Set(&home_batter_nearly_beanId);
    road_batter_nearly_beanHandle.Set(&road_batter_nearly_beanId);
    poor_runnerHandle.Set(&poor_runnerId);
    poor_hitterHandle.Set(&poor_hitterId);
    poor_fieldingHandle.Set(&poor_fieldingId);
    poor_pitcherHandle.Set(&poor_pitcherId);
    home_pitcher_specificHandle.Set(&home_pitcher_specificId);
    home_batter_intentional_ballHandle.Set(&home_batter_intentional_ballId);
    road_batter_intentional_ballHandle.Set(&road_batter_intentional_ballId);
    intentional_ball_genericHandle.Set(&intentional_ball_genericId);
    home_run_scoredHandle.Set(&home_run_scoredId);
    road_run_scoredHandle.Set(&road_run_scoredId);
    road_player_general_outHandle.Set(&road_player_general_outId);
    road_team_general_outHandle.Set(&road_team_general_outId);
    home_attempt_stealHandle.Set(&home_attempt_stealId);
    road_attempt_stealHandle.Set(&road_attempt_stealId);
    home_batter_swinging_strikeHandle.Set(&home_batter_swinging_strikeId);
    home_subbed_reliefHandle.Set(&home_subbed_reliefId);
    home_subbed_starter_negHandle.Set(&home_subbed_starter_negId);
    home_subbed_starterHandle.Set(&home_subbed_starterId);
    road_subbed_reliefHandle.Set(&road_subbed_reliefId);
    road_subbed_starterHandle.Set(&road_subbed_starterId);
    throw_errorHandle.Set(&throw_errorId);
    home_plyr_ump_argueHandle.Set(&home_plyr_ump_argueId);
    ump_bad_call_genericHandle.Set(&ump_bad_call_genericId);
    pitch_ump_bad_callHandle.Set(&pitch_ump_bad_callId);
    road_plyr_ump_argueHandle.Set(&road_plyr_ump_argueId);
    wild_pitch_roadHandle.Set(&wild_pitch_roadId);
    wild_pitch_homeHandle.Set(&wild_pitch_homeId);
    mound_visit_home_negHandle.Set(&mound_visit_home_negId);
    mound_visit_home_posHandle.Set(&mound_visit_home_posId);
    mound_visit_home_neutralHandle.Set(&mound_visit_home_neutralId);
    mound_visit_road_negHandle.Set(&mound_visit_road_negId);
    mound_visit_road_posHandle.Set(&mound_visit_road_posId);
    mound_visit_road_neutralHandle.Set(&mound_visit_road_neutralId);
    check_swing_home_posHandle.Set(&check_swing_home_posId);
    check_swing_home_negHandle.Set(&check_swing_home_negId);
    check_swing_road_posHandle.Set(&check_swing_road_posId);
    check_swing_road_negHandle.Set(&check_swing_road_negId);
    ejection_homeHandle.Set(&ejection_homeId);
    ejection_roadHandle.Set(&ejection_roadId);
    warning_homeHandle.Set(&warning_homeId);
    warning_roadHandle.Set(&warning_roadId);
    pickoff_attempt_homebattingHandle.Set(&pickoff_attempt_homebattingId);
    pickoff_attempt_roadbattingHandle.Set(&pickoff_attempt_roadbattingId);
    doubleplay_homebattingHandle.Set(&doubleplay_homebattingId);
    doubleplay_roadbattingHandle.Set(&doubleplay_roadbattingId);
    wood_impactHandle.Set(&wood_impactId);
    metal_impactHandle.Set(&metal_impactId);
    reward_sfxHandle.Set(&reward_sfxId);
    chainlinkfence_impactHandle.Set(&chainlinkfence_impactId);
    trampoline_impactHandle.Set(&trampoline_impactId);
    ball_hit_groundHandle.Set(&ball_hit_groundId);
    lawnmower1Handle.Set(&lawnmower1Id);
    lawnmower2Handle.Set(&lawnmower2Id);
    lawnmower3Handle.Set(&lawnmower3Id);
    ambienceHandle.Set(&ambienceId);
    numbersupHandle.Set(&numbersupId);
    numbersdownHandle.Set(&numbersdownId);
    numbersredHandle.Set(&numbersredId);
    round_passedHandle.Set(&round_passedId);
    round_failedHandle.Set(&round_failedId);
    pitchcountHandle.Set(&pitchcountId);
    zoneHandle.Set(&zoneId);
    foulballHandle.Set(&foulballId);
    foul_poleHandle.Set(&foul_poleId);
    foul_wallHandle.Set(&foul_wallId);
    scorebarappearHandle.Set(&scorebarappearId);
    scorebarupHandle.Set(&scorebarupId);
    scorebardownHandle.Set(&scorebardownId);
    grid_hitHandle.Set(&grid_hitId);
    lowscoreINHandle.Set(&lowscoreINId);
    hiscoreHandle.Set(&hiscoreId);
    blocks1_moveHandle.Set(&blocks1_moveId);
    blocks2_moveHandle.Set(&blocks2_moveId);
    wrong_pitchHandle.Set(&wrong_pitchId);
    miss_gridHandle.Set(&miss_gridId);
    timerHandle.Set(&timerId);
    timerfiveHandle.Set(&timerfiveId);
    checkpointHandle.Set(&checkpointId);
    crowd_ambience_pitchminiHandle.Set(&crowd_ambience_pitchminiId);
    randompenHandle.Set(&randompenId);
    gMasterVolHandle.Set(&gMasterVolId);
    gAEMSmaxVolHandle.Set(&gAEMSmaxVolId);
    gPitcher_throw_VolHandle.Set(&gPitcher_throw_VolId);
    gBackcatcher_catch_VolHandle.Set(&gBackcatcher_catch_VolId);
    gCollision_VolHandle.Set(&gCollision_VolId);
    gBall_hit_wall_VolHandle.Set(&gBall_hit_wall_VolId);
    gBat_hit_VolHandle.Set(&gBat_hit_VolId);
    gBat_swing_VolHandle.Set(&gBat_swing_VolId);
    gReg_catch_VolHandle.Set(&gReg_catch_VolId);
    gReg_throw_VolHandle.Set(&gReg_throw_VolId);
    gPitchWhoosh_VolHandle.Set(&gPitchWhoosh_VolId);
    gCRWD_ram_VolHandle.Set(&gCRWD_ram_VolId);
    gCRWD_histream_VolHandle.Set(&gCRWD_histream_VolId);
    gCRWD_lowstream_VolHandle.Set(&gCRWD_lowstream_VolId);
    gCRWD_reacts_gen_VolHandle.Set(&gCRWD_reacts_gen_VolId);
    gBat_bunt_VolHandle.Set(&gBat_bunt_VolId);
    gSlide_VolHandle.Set(&gSlide_VolId);
    gBall_bounce_VolHandle.Set(&gBall_bounce_VolId);
    gBat_drop_VolHandle.Set(&gBat_drop_VolId);
    gApplause_VolHandle.Set(&gApplause_VolId);
    gCheer_VolHandle.Set(&gCheer_VolId);
    gAnticipation_VolHandle.Set(&gAnticipation_VolId);
    gIntensityHandle.Set(&gIntensityId);
    gTensionHandle.Set(&gTensionId);
    gTension_VolHandle.Set(&gTension_VolId);
    gBoo_VolHandle.Set(&gBoo_VolId);
    gOh_VolHandle.Set(&gOh_VolId);
    gOhBoo_VolHandle.Set(&gOhBoo_VolId);
    gBooFOLLOWOH_VolHandle.Set(&gBooFOLLOWOH_VolId);
    gCheerApls_VolHandle.Set(&gCheerApls_VolId);
    gAplsFOLLOWCHEER_VolHandle.Set(&gAplsFOLLOWCHEER_VolId);
    gOhApplause_VolHandle.Set(&gOhApplause_VolId);
    gAplsFOLLOWOH_VolHandle.Set(&gAplsFOLLOWOH_VolId);
    gOhCheer_VolHandle.Set(&gOhCheer_VolId);
    gCheerFOLLOWOH_VolHandle.Set(&gCheerFOLLOWOH_VolId);
    gCheerapplsSHORT_VolHandle.Set(&gCheerapplsSHORT_VolId);
    gApplsSHORTFOLLOWcheer_VolHandle.Set(&gApplsSHORTFOLLOWcheer_VolId);
    gHit_by_pitch_VolHandle.Set(&gHit_by_pitch_VolId);
    gHelmetHit_VolHandle.Set(&gHelmetHit_VolId);
    gUmpire_VolHandle.Set(&gUmpire_VolId);
    gBat_break_VolHandle.Set(&gBat_break_VolId);
    gHRD_music_VolHandle.Set(&gHRD_music_VolId);
    gFull_Count_VolHandle.Set(&gFull_Count_VolId);
    gIntensityThresholdHandle.Set(&gIntensityThresholdId);
    gTensionThresholdHandle.Set(&gTensionThresholdId);
    gBatterDitty_VolHandle.Set(&gBatterDitty_VolId);
    gVendor_VolHandle.Set(&gVendor_VolId);
    gHeckle_VolHandle.Set(&gHeckle_VolId);
    gIntro_inningtrans_crowd_VolHandle.Set(&gIntro_inningtrans_crowd_VolId);
    gCrowdstream_on_or_offHandle.Set(&gCrowdstream_on_or_offId);
    gMetalImpact_VolHandle.Set(&gMetalImpact_VolId);
    gRewardSfx_VolHandle.Set(&gRewardSfx_VolId);
    gWoodImpact_VolHandle.Set(&gWoodImpact_VolId);
    gTrampolineImpact_VolHandle.Set(&gTrampolineImpact_VolId);
    gBallHitGround_VolHandle.Set(&gBallHitGround_VolId);
    gLawnmower1_VolHandle.Set(&gLawnmower1_VolId);
    gLawnmower2_VolHandle.Set(&gLawnmower2_VolId);
    gLawnmower3_VolHandle.Set(&gLawnmower3_VolId);
    gAmbience_VolHandle.Set(&gAmbience_VolId);
    gRandomAmb_VolHandle.Set(&gRandomAmb_VolId);
    gChainlinkfence_VolHandle.Set(&gChainlinkfence_VolId);
    gNumbersup_VolHandle.Set(&gNumbersup_VolId);
    gNumbersdown_VolHandle.Set(&gNumbersdown_VolId);
    gNumbersred_VolHandle.Set(&gNumbersred_VolId);
    gRoundPassed_VolHandle.Set(&gRoundPassed_VolId);
    gRoundFailed_VolHandle.Set(&gRoundFailed_VolId);
    gFoulBall_VolHandle.Set(&gFoulBall_VolId);
    gFoulPole_VolHandle.Set(&gFoulPole_VolId);
    gFoulWall_VolHandle.Set(&gFoulWall_VolId);
    gScoreBar_VolHandle.Set(&gScoreBar_VolId);
    gPitchCount_VolHandle.Set(&gPitchCount_VolId);
    gZone_VolHandle.Set(&gZone_VolId);
    gGridHit_VolHandle.Set(&gGridHit_VolId);
    gBlocks1move_VolHandle.Set(&gBlocks1move_VolId);
    gBlocks2move_VolHandle.Set(&gBlocks2move_VolId);
    gWrongPitch_VolHandle.Set(&gWrongPitch_VolId);
    gMissGrid_VolHandle.Set(&gMissGrid_VolId);
    gTimer_VolHandle.Set(&gTimer_VolId);
    gCheckpoint_VolHandle.Set(&gCheckpoint_VolId);
    gCrwdAmbPtchMINI_VolHandle.Set(&gCrwdAmbPtchMINI_VolId);
    gLowscoreIN_VolHandle.Set(&gLowscoreIN_VolId);
    gLowscoreOUT_VolHandle.Set(&gLowscoreOUT_VolId);
    gScorebarappear_VolHandle.Set(&gScorebarappear_VolId);
    gHiscore_VolHandle.Set(&gHiscore_VolId);
    gTimerfive_VolHandle.Set(&gTimerfive_VolId);
    gRandomPen_VolHandle.Set(&gRandomPen_VolId);
}

#endif
