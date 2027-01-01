#include "common/audio/speechrequest.h"

#include "common/audio/speechparms.h"
#include "common/audio/speechstate.h"

extern "C" int ReportDebugMessage(const char* format, ...);

SpeechRequest gNoSpeechRequest;

// One case of the switches below. What it does with its line's parameters calls them parms.
#define SPEECH_LINE(event, line, action)                                                                        \
    case SPEECH_EVENT_##event: {                                                                                \
        SpeechParms& parms = (line).mParms;                                                                     \
        action                                                                                                  \
        break;                                                                                                  \
    }

// How many parameters of the event FillSpeechRequest leaves to whoever makes the request.
int GetOpenParameterCount(SpeechEvent event)
{
    switch (event) {
    case SPEECH_EVENT_bunting_ability:
        return 0;
    case SPEECH_EVENT_pitcher_batting:
        return 0;
    case SPEECH_EVENT_contact_hitter:
        return 0;
    case SPEECH_EVENT_success_vrs_left_handers:
        return 0;
    case SPEECH_EVENT_success_vrs_right_handers:
        return 0;
    case SPEECH_EVENT_switch_hitters_best_side:
        return 0;
    case SPEECH_EVENT_pitcherStamina:
        return 0;
    case SPEECH_EVENT_pitcherSize:
        return 0;
    case SPEECH_EVENT_pitcherWinsandLosses:
        return 0;
    case SPEECH_EVENT_pitcherInningsandAverages:
        return 0;
    case SPEECH_EVENT_pitcherKper9Innings:
        return 0;
    case SPEECH_EVENT_pitcherBBper9innings:
        return 0;
    case SPEECH_EVENT_pitcherKinSeason:
        return 0;
    case SPEECH_EVENT_cyYoungAward:
        return 0;
    case SPEECH_EVENT_pitcherArmAngle:
        return 0;
    case SPEECH_EVENT_rolaidsReliefAward:
        return 0;
    case SPEECH_EVENT_pitchersYearsInLeague:
        return 0;
    case SPEECH_EVENT_pitcherNumberofPitches:
        return 0;
    case SPEECH_EVENT_pitcherNumberofGoodPitches:
        return 0;
    case SPEECH_EVENT_mow_pattern_comment:
        return 0;
    case SPEECH_EVENT_temperature_comment:
        return 0;
    case SPEECH_EVENT_firmament_opacity_comment:
        return 0;
    case SPEECH_EVENT_ARMngArgsDscsnNEjct:
        return 0;
    case SPEECH_EVENT_ARMngArgsDscsnEjct:
        return 0;
    case SPEECH_EVENT_ARMngArgsDsgrmNEjct:
        return 0;
    case SPEECH_EVENT_ARMngArgsDsgrmEjct:
        return 0;
    case SPEECH_EVENT_ARMngArgsFghtNEjct:
        return 0;
    case SPEECH_EVENT_ARMngArgsFghtEjct:
        return 0;
    case SPEECH_EVENT_ARDgtRctMdBstNEjct:
        return 0;
    case SPEECH_EVENT_ARDgtRctMdBstEjct:
        return 0;
    case SPEECH_EVENT_ARDgtRctMdPnltyNEjct:
        return 0;
    case SPEECH_EVENT_ARDgtRctMdPnltyEjct:
        return 0;
    case SPEECH_EVENT_Walk_Pitch_was_Corner_strike:
        return 0;
    case SPEECH_EVENT_Walk_Pitch_was_High_low_strike:
        return 0;
    case SPEECH_EVENT_safe_called_out_cc:
        return 0;
    case SPEECH_EVENT_out_called_safe_cc:
        return 0;
    case SPEECH_EVENT_pitcher_vrs_pitcher_cc:
        return 0;
    case SPEECH_EVENT_long_at_bat:
        return 0;
    case SPEECH_EVENT_too_many_balls_cc:
        return 0;
    case SPEECH_EVENT_too_many_mistake_pitches_cc:
        return 0;
    case SPEECH_EVENT_on_deck_cc:
        return 0;
    case SPEECH_EVENT_mnyPtchsOfSameType:
        return 0;
    case SPEECH_EVENT_mnyPtchsOfSameTypePstBall:
        return 0;
    case SPEECH_EVENT_mnyPtchsOfSameTypePstStrk:
        return 0;
    case SPEECH_EVENT_bean_almost_cc:
        return 0;
    case SPEECH_EVENT_foul_cc:
        return 0;
    case SPEECH_EVENT_strike_wcheckswing_cc:
        return 0;
    case SPEECH_EVENT_ball_w_checked_swing:
        return 0;
    case SPEECH_EVENT_strike_misexecuted_swing_cc:
        return 0;
    case SPEECH_EVENT_doubleplay_pre_cc:
        return 0;
    case SPEECH_EVENT_scoring_opportunity_cc:
        return 0;
    case SPEECH_EVENT_hit_not_cc:
        return 0;
    case SPEECH_EVENT_hit_not_off_bad_pitch_cc:
        return 0;
    case SPEECH_EVENT_many_balls_cc_catcher:
        return 0;
    case SPEECH_EVENT_many_balls_cc_pitcher:
        return 0;
    case SPEECH_EVENT_hit_and_run_pre_cc:
        return 0;
    case SPEECH_EVENT_penultimate_inning_cc:
        return 0;
    case SPEECH_EVENT_strikeout_3pitch_cc:
        return 0;
    case SPEECH_EVENT_strikeout_on_obvious_ball_cc:
        return 0;
    case SPEECH_EVENT_strikeouts_in_game:
        return 0;
    case SPEECH_EVENT_strikeout_foul_tip:
        return 0;
    case SPEECH_EVENT_strikeout_3pitch_level_1:
        return 0;
    case SPEECH_EVENT_strikeout_from_ahead_cc:
        return 0;
    case SPEECH_EVENT_strikeout_from_behind_cc:
        return 0;
    case SPEECH_EVENT_strike_missed_bunt:
        return 0;
    case SPEECH_EVENT_strike_fouled_bunt_cc:
        return 0;
    case SPEECH_EVENT_strike_obvious_ball:
        return 0;
    case SPEECH_EVENT_strike_failed_checkswing:
        return 0;
    case SPEECH_EVENT_unsuccessful_squeezeplay:
        return 0;
    case SPEECH_EVENT_strikeout_foul_bunt_cc:
        return 0;
    case SPEECH_EVENT_strikeout_foul_bunt:
        return 0;
    case SPEECH_EVENT_bunt_pre_pitcher_at_bat_cc:
        return 0;
    case SPEECH_EVENT_bunt_unsuccessful_rnr_no_advnc:
        return 0;
    case SPEECH_EVENT_buntUnsuccessfulRnrNoAdvnc_cc:
        return 0;
    case SPEECH_EVENT_bunt_pstply:
        return 0;
    case SPEECH_EVENT_bunt_cc:
        return 0;
    case SPEECH_EVENT_bunting_strikeout_cc:
        return 0;
    case SPEECH_EVENT_penultimate_inning:
        return 0;
    case SPEECH_EVENT_3rd_out_ends_top_of_inning:
        return 0;
    case SPEECH_EVENT_3rd_out_ends_bttm_of_inning:
        return 0;
    case SPEECH_EVENT_out_which_forces_extra_innings:
        return 0;
    case SPEECH_EVENT_batter_hits_and_at_bats:
        return 0;
    case SPEECH_EVENT_send_runner_cc:
        return 0;
    case SPEECH_EVENT_strikeouts_in_game_batter_cc:
        return 0;
    case SPEECH_EVENT_first_pitch_of_game:
        return 0;
    case SPEECH_EVENT_first_pitch_of_game_strike:
        return 0;
    case SPEECH_EVENT_first_pitch_of_game_ball:
        return 0;
    case SPEECH_EVENT_ball_wcheckswing_cc:
        return 0;
    case SPEECH_EVENT_pitcher_catches_comebacker:
        return 0;
    case SPEECH_EVENT_penultimate_worldSeriesWin:
        return 0;
    case SPEECH_EVENT_ptcom_stuff_cc:
        return 0;
    case SPEECH_EVENT_ptcom_no_stuff_cc:
        return 0;
    case SPEECH_EVENT_batter_accolade:
        return 2;
    case SPEECH_EVENT_on_deck:
        return 4;
    case SPEECH_EVENT_milestone:
        return 5;
    default:
        return 0;
    }
}

// Fills in what the line needs to know, from how the play and the game stand.
void FillSpeechRequest(SpeechRequest* request, PlayState* play)
{
    switch (request->mEvent) {
    SPEECH_LINE(bunting_ability, *request, parms[1] = play->GetBuntingMask();)
    SPEECH_LINE(contact_hitter, *request,
        parms[1] = play->GetContactMask();
        parms[2] = play->GetBatterHandMask();)
    SPEECH_LINE(success_vrs_left_handers, *request,
        parms[1] = play->GetBatterHandMask();
        parms[2] = play->GetAgainstLeftMask();)
    SPEECH_LINE(success_vrs_right_handers, *request,
        parms[1] = play->GetBatterHandMask();
        parms[2] = play->GetAgainstRightMask();)
    SPEECH_LINE(switch_hitters_best_side, *request,
        parms[1] = play->GetBatterIntroMask();
        parms[2] = play->GetBetterSideMask();)
    SPEECH_LINE(pitcherStamina, *request, parms[1] = play->GetStaminaMask();)
    SPEECH_LINE(pitcherSize, *request, parms[1] = play->GetPitcherSizeMask();)
    SPEECH_LINE(pitcherWinsandLosses, *request,
        parms[1] = play->GetPitcherLosses();
        parms[2] = play->GetPitcherWins();)
    SPEECH_LINE(pitcherInningsandAverages, *request,
        parms[1] = play->GetOpponentAverage();
        parms[2] = play->GetPitcherInnings();
        parms[3] = play->GetOpponentAverageMask();)
    SPEECH_LINE(pitcherKper9Innings, *request, parms[1] = play->GetStrikeoutsPerNine();)
    SPEECH_LINE(pitcherBBper9innings, *request, parms[1] = play->GetWalksPerNine();)
    SPEECH_LINE(pitcherKinSeason, *request, parms[1] = play->GetPitcherSeasonStrikeouts();)
    SPEECH_LINE(cyYoungAward, *request, parms[1] = play->GetCyYoungAwards();)
    SPEECH_LINE(pitcherArmAngle, *request, parms[1] = play->GetArmAngle();)
    SPEECH_LINE(rolaidsReliefAward, *request, parms[1] = play->GetReliefAwards();)
    SPEECH_LINE(pitchersYearsInLeague, *request, parms[1] = play->GetYearsInLeague();)
    SPEECH_LINE(pitcherNumberofPitches, *request, parms[1] = play->GetPitchCountMask();)
    SPEECH_LINE(pitcherNumberofGoodPitches, *request,
        parms[1] = play->GetPitcherHandMask();
        parms[2] = play->GetGoodPitchCountMask();)
    SPEECH_LINE(mow_pattern_comment, *request, parms[1] = play->GetMowPatternMask();)
    SPEECH_LINE(temperature_comment, *request, parms[1] = play->GetTemperatureMask();)
    SPEECH_LINE(firmament_opacity_comment, *request, parms[1] = play->GetCloudCoverMask();)
    SPEECH_LINE(milestone, *request, parms[4] = play->GetBatterNameNumber();)
    SPEECH_LINE(pitcher_batting, *request, parms[1] = play->GetBatterStrengthsMask();)
    SPEECH_LINE(on_deck_cc, *request, parms[1] = play->GetBatterStrengthsMask();)
    SPEECH_LINE(mnyPtchsOfSameType, *request,
        parms[1] = play->GetPitcherControlMask();
        parms[2] = play->GetPitchTypeMask();
        parms[3] = play->GetGameThirdMask();
        parms[4] = play->GetAccuracyMask();
        parms[5] = play->GetRepeatedPitchMask();)
    SPEECH_LINE(mnyPtchsOfSameTypePstBall, *request,
        parms[1] = play->GetPitchLocationMask();
        parms[2] = play->GetCheckedSwingMask();
        parms[3] = play->GetPitcherControlMask();
        parms[4] = play->GetAccuracyMask();
        parms[5] = play->GetPitchTypeMask();
        parms[6] = play->GetGameThirdMask();
        parms[7] = play->GetAimMask();)
    SPEECH_LINE(mnyPtchsOfSameTypePstStrk, *request,
        parms[1] = play->GetRepeatedPitchMask();
        parms[2] = play->GetAccuracyMask();
        parms[3] = play->GetPitchTypeMask();
        parms[4] = play->GetGameThirdMask();
        parms[5] = play->GetPitchQualityMask();
        parms[6] = play->GetLeadMask();
        parms[7] = play->GetPitcherControlMask();
        parms[8] = play->GetCheckedSwingMask();
        parms[9] = play->GetAimMask();
        parms[10] = play->GetPitchZoneMask();
        parms[11] = play->GetCountMask();)
    SPEECH_LINE(bean_almost_cc, *request, parms[1] = play->GetRandomBit();)
    SPEECH_LINE(foul_cc, *request,
        parms[1] = play->GetFoulAreaMask();
        parms[2] = play->GetHitSideMask();
        parms[3] = play->GetSwingTimingMask();)
    SPEECH_LINE(doubleplay_pre_cc, *request, parms[1] = play->GetSpeedMask();)
    SPEECH_LINE(hit_not_cc, *request,
        parms[1] = play->GetBatContactMask();
        parms[2] = play->GetHitStrengthMask();)
    SPEECH_LINE(many_balls_cc_catcher, *request,
        parms[1] = play->GetCheckedSwingMask();
        parms[2] = play->GetAimMask();
        parms[3] = play->GetPitcherControlMask();
        parms[4] = play->GetGameThirdMask();
        parms[5] = play->GetCountMask();)
    SPEECH_LINE(many_balls_cc_pitcher, *request,
        parms[1] = play->GetPitchLocationMask();
        parms[2] = play->GetCheckedSwingMask();
        parms[3] = play->GetPitcherControlMask();
        parms[4] = play->GetAccuracyMask();
        parms[5] = play->GetGameThirdMask();
        parms[6] = play->GetAimMask();
        parms[7] = play->GetCountMask();
        parms[8] = play->GetLeadMask();)
    SPEECH_LINE(hit_and_run_pre_cc, *request,
        parms[1] = play->GetSpeedMask();
        parms[2] = play->GetBatterStrengthsMask();)
    SPEECH_LINE(penultimate_inning_cc, *request,
        parms[1] = play->GetMatchupMask();
        parms[2] = play->GetScoreComparisonMask();
        parms[3] = play->GetSeriesGameMask();
        parms[4] = play->GetLeadMask();)
    SPEECH_LINE(strikeout_on_obvious_ball_cc, *request,
        parms[1] = play->GetCheckedSwingMask();
        parms[2] = play->GetCountMask();
        parms[3] = play->GetAccuracyMask();
        parms[4] = play->GetPitchTypeMask();
        parms[5] = play->GetPitchLocationMask();
        parms[6] = play->GetRandomBit();)
    SPEECH_LINE(strikeouts_in_game, *request,
        parms[1] = play->GetPitcherStrikeoutsMask();
        parms[2] = play->GetPitcherNameNumber();)
    SPEECH_LINE(strikeout_3pitch_level_1, *request,
        parms[1] = play->GetRandomBit();
        parms[2] = play->GetGameThirdMask();
        parms[3] = play->GetLeadMask();)
    SPEECH_LINE(strike_obvious_ball, *request,
        parms[1] = play->GetCheckedSwingMask();
        parms[2] = play->GetAimMask();
        parms[3] = play->GetPitchLocationMask();)
    SPEECH_LINE(ball_w_checked_swing, *request, parms[1] = play->GetCheckedSwingMask();)
    SPEECH_LINE(strike_failed_checkswing, *request, parms[1] = play->GetCheckedSwingMask();)
    SPEECH_LINE(bunt_pre_pitcher_at_bat_cc, *request,
        parms[1] = play->GetRunnersMask();
        parms[2] = play->GetBuntMask();)
    SPEECH_LINE(bunt_unsuccessful_rnr_no_advnc, *request,
        parms[1] = play->GetRunnersMask();
        parms[2] = play->GetBuntMask();)
    SPEECH_LINE(scoring_opportunity_cc, *request, parms[1] = play->GetRunnersMask();)
    SPEECH_LINE(buntUnsuccessfulRnrNoAdvnc_cc, *request, parms[1] = play->GetRunnersMask();)
    SPEECH_LINE(strike_fouled_bunt_cc, *request, parms[1] = play->GetBuntMask();)
    SPEECH_LINE(strikeout_foul_bunt_cc, *request, parms[1] = play->GetBuntMask();)
    SPEECH_LINE(strikeout_foul_bunt, *request, parms[1] = play->GetBuntMask();)
    SPEECH_LINE(bunt_pstply, *request, parms[1] = play->GetBuntMask();)
    SPEECH_LINE(bunt_cc, *request,
        parms[1] = play->GetBuntMask();
        parms[2] = play->GetBatterNameNumber();)
    SPEECH_LINE(bunting_strikeout_cc, *request,
        parms[1] = play->GetBuntMask();
        parms[2] = play->GetBatterName();)
    SPEECH_LINE(penultimate_inning, *request,
        parms[1] = play->GetGameScoreMask();
        parms[2] = play->GetLeadMask();
        parms[3] = play->GetInningStateMask();)
    SPEECH_LINE(3rd_out_ends_top_of_inning, *request,
        parms[1] = play->GetStrandedRunnersMask();
        parms[2] = play->GetInningBit();
        parms[3] = play->GetBattingTeamName();)
    SPEECH_LINE(3rd_out_ends_bttm_of_inning, *request,
        parms[1] = play->GetStrandedRunnersMask();
        parms[2] = play->GetInningBit();
        parms[3] = play->GetBattingTeamName();
        parms[4] = play->GetInningsLeftMask();)
    SPEECH_LINE(batter_hits_and_at_bats, *request,
        parms[1] = play->GetHitsMask();
        parms[2] = play->GetAtBatsMask();)
    SPEECH_LINE(send_runner_cc, *request,
        parms[1] = play->GetCountBit();
        parms[2] = play->GetOutsMask();
        parms[3] = play->GetBatterStrengthsMask();
        parms[4] = play->GetPitchQualityMask();
        parms[5] = play->GetRunnersMask();)
    SPEECH_LINE(strikeouts_in_game_batter_cc, *request, parms[1] = play->GetBatterStrikeoutsMask();)
    SPEECH_LINE(pitcher_catches_comebacker, *request, parms[1] = play->GetHitKindMask();)
    SPEECH_LINE(batter_accolade, *request, )
    SPEECH_LINE(ARMngArgsDscsnNEjct, *request, )
    SPEECH_LINE(ARMngArgsDscsnEjct, *request, )
    SPEECH_LINE(ARMngArgsDsgrmNEjct, *request, )
    SPEECH_LINE(ARMngArgsDsgrmEjct, *request, )
    SPEECH_LINE(ARMngArgsFghtNEjct, *request, )
    SPEECH_LINE(ARMngArgsFghtEjct, *request, )
    SPEECH_LINE(ARDgtRctMdBstNEjct, *request, )
    SPEECH_LINE(ARDgtRctMdBstEjct, *request, )
    SPEECH_LINE(ARDgtRctMdPnltyNEjct, *request, )
    SPEECH_LINE(ARDgtRctMdPnltyEjct, *request, )
    SPEECH_LINE(Walk_Pitch_was_Corner_strike, *request, )
    SPEECH_LINE(Walk_Pitch_was_High_low_strike, *request, )
    SPEECH_LINE(safe_called_out_cc, *request, )
    SPEECH_LINE(out_called_safe_cc, *request, )
    SPEECH_LINE(pitcher_vrs_pitcher_cc, *request, )
    SPEECH_LINE(on_deck, *request, )
    SPEECH_LINE(long_at_bat, *request, )
    SPEECH_LINE(too_many_balls_cc, *request, )
    SPEECH_LINE(too_many_mistake_pitches_cc, *request, )
    SPEECH_LINE(strike_wcheckswing_cc, *request, )
    SPEECH_LINE(strike_misexecuted_swing_cc, *request, )
    SPEECH_LINE(hit_not_off_bad_pitch_cc, *request, )
    SPEECH_LINE(strikeout_3pitch_cc, *request, )
    SPEECH_LINE(strikeout_foul_tip, *request, )
    SPEECH_LINE(strikeout_from_ahead_cc, *request, )
    SPEECH_LINE(strikeout_from_behind_cc, *request, )
    SPEECH_LINE(strike_missed_bunt, *request, )
    SPEECH_LINE(unsuccessful_squeezeplay, *request, )
    SPEECH_LINE(out_which_forces_extra_innings, *request, )
    SPEECH_LINE(first_pitch_of_game, *request, )
    SPEECH_LINE(first_pitch_of_game_strike, *request, )
    SPEECH_LINE(first_pitch_of_game_ball, *request, )
    SPEECH_LINE(ball_wcheckswing_cc, *request, )
    SPEECH_LINE(penultimate_worldSeriesWin, *request, )
    SPEECH_LINE(ptcom_stuff_cc, *request, )
    SPEECH_LINE(ptcom_no_stuff_cc, *request, )
    default:
        ReportDebugMessage("Attempt to create event number %d failed\n", request->mEvent);
        break;
    }
}

// Moves the numbers that are read out down to where their recordings start.
void ShiftNumbers(SpeechRequest* request)
{
    switch (request->mEvent) {
    SPEECH_LINE(bunting_ability, *request, )
    SPEECH_LINE(pitcher_batting, *request, )
    SPEECH_LINE(contact_hitter, *request, )
    SPEECH_LINE(success_vrs_left_handers, *request, )
    SPEECH_LINE(success_vrs_right_handers, *request, )
    SPEECH_LINE(switch_hitters_best_side, *request, )
    SPEECH_LINE(batter_accolade, *request, )
    SPEECH_LINE(pitcherStamina, *request, )
    SPEECH_LINE(pitcherSize, *request, )
    SPEECH_LINE(pitcherWinsandLosses, *request, )
    SPEECH_LINE(pitcherKper9Innings, *request, )
    SPEECH_LINE(pitcherBBper9innings, *request, )
    SPEECH_LINE(cyYoungAward, *request, )
    SPEECH_LINE(pitcherArmAngle, *request, )
    SPEECH_LINE(rolaidsReliefAward, *request, )
    SPEECH_LINE(pitchersYearsInLeague, *request, )
    SPEECH_LINE(pitcherNumberofPitches, *request, )
    SPEECH_LINE(pitcherNumberofGoodPitches, *request, )
    SPEECH_LINE(mow_pattern_comment, *request, )
    SPEECH_LINE(temperature_comment, *request, )
    SPEECH_LINE(firmament_opacity_comment, *request, )
    SPEECH_LINE(ARMngArgsDscsnNEjct, *request, )
    SPEECH_LINE(ARMngArgsDscsnEjct, *request, )
    SPEECH_LINE(ARMngArgsDsgrmNEjct, *request, )
    SPEECH_LINE(ARMngArgsDsgrmEjct, *request, )
    SPEECH_LINE(ARMngArgsFghtNEjct, *request, )
    SPEECH_LINE(ARMngArgsFghtEjct, *request, )
    SPEECH_LINE(ARDgtRctMdBstNEjct, *request, )
    SPEECH_LINE(ARDgtRctMdBstEjct, *request, )
    SPEECH_LINE(ARDgtRctMdPnltyNEjct, *request, )
    SPEECH_LINE(ARDgtRctMdPnltyEjct, *request, )
    SPEECH_LINE(Walk_Pitch_was_Corner_strike, *request, )
    SPEECH_LINE(Walk_Pitch_was_High_low_strike, *request, )
    SPEECH_LINE(safe_called_out_cc, *request, )
    SPEECH_LINE(out_called_safe_cc, *request, )
    SPEECH_LINE(pitcher_vrs_pitcher_cc, *request, )
    SPEECH_LINE(on_deck, *request, )
    SPEECH_LINE(milestone, *request, )
    SPEECH_LINE(long_at_bat, *request, )
    SPEECH_LINE(too_many_balls_cc, *request, )
    SPEECH_LINE(too_many_mistake_pitches_cc, *request, )
    SPEECH_LINE(on_deck_cc, *request, )
    SPEECH_LINE(mnyPtchsOfSameType, *request, )
    SPEECH_LINE(mnyPtchsOfSameTypePstBall, *request, )
    SPEECH_LINE(mnyPtchsOfSameTypePstStrk, *request, )
    SPEECH_LINE(bean_almost_cc, *request, )
    SPEECH_LINE(foul_cc, *request, )
    SPEECH_LINE(strike_wcheckswing_cc, *request, )
    SPEECH_LINE(ball_w_checked_swing, *request, )
    SPEECH_LINE(strike_misexecuted_swing_cc, *request, )
    SPEECH_LINE(doubleplay_pre_cc, *request, )
    SPEECH_LINE(scoring_opportunity_cc, *request, )
    SPEECH_LINE(hit_not_cc, *request, )
    SPEECH_LINE(hit_not_off_bad_pitch_cc, *request, )
    SPEECH_LINE(many_balls_cc_catcher, *request, )
    SPEECH_LINE(many_balls_cc_pitcher, *request, )
    SPEECH_LINE(hit_and_run_pre_cc, *request, )
    SPEECH_LINE(penultimate_inning_cc, *request, )
    SPEECH_LINE(strikeout_3pitch_cc, *request, )
    SPEECH_LINE(strikeout_on_obvious_ball_cc, *request, )
    SPEECH_LINE(strikeouts_in_game, *request, )
    SPEECH_LINE(strikeout_foul_tip, *request, )
    SPEECH_LINE(strikeout_3pitch_level_1, *request, )
    SPEECH_LINE(strikeout_from_ahead_cc, *request, )
    SPEECH_LINE(strikeout_from_behind_cc, *request, )
    SPEECH_LINE(strike_missed_bunt, *request, )
    SPEECH_LINE(strike_fouled_bunt_cc, *request, )
    SPEECH_LINE(strike_obvious_ball, *request, )
    SPEECH_LINE(strike_failed_checkswing, *request, )
    SPEECH_LINE(unsuccessful_squeezeplay, *request, )
    SPEECH_LINE(strikeout_foul_bunt_cc, *request, )
    SPEECH_LINE(strikeout_foul_bunt, *request, )
    SPEECH_LINE(bunt_pre_pitcher_at_bat_cc, *request, )
    SPEECH_LINE(bunt_unsuccessful_rnr_no_advnc, *request, )
    SPEECH_LINE(buntUnsuccessfulRnrNoAdvnc_cc, *request, )
    SPEECH_LINE(bunt_pstply, *request, )
    SPEECH_LINE(bunt_cc, *request, )
    SPEECH_LINE(bunting_strikeout_cc, *request, )
    SPEECH_LINE(penultimate_inning, *request, )
    SPEECH_LINE(3rd_out_ends_top_of_inning, *request, )
    SPEECH_LINE(3rd_out_ends_bttm_of_inning, *request, )
    SPEECH_LINE(out_which_forces_extra_innings, *request, )
    SPEECH_LINE(batter_hits_and_at_bats, *request, )
    SPEECH_LINE(send_runner_cc, *request, )
    SPEECH_LINE(strikeouts_in_game_batter_cc, *request, )
    SPEECH_LINE(first_pitch_of_game, *request, )
    SPEECH_LINE(first_pitch_of_game_strike, *request, )
    SPEECH_LINE(first_pitch_of_game_ball, *request, )
    SPEECH_LINE(ball_wcheckswing_cc, *request, )
    SPEECH_LINE(pitcher_catches_comebacker, *request, )
    SPEECH_LINE(penultimate_worldSeriesWin, *request, )
    SPEECH_LINE(ptcom_stuff_cc, *request, )
    SPEECH_LINE(ptcom_no_stuff_cc, *request, )
    SPEECH_LINE(pitcherInningsandAverages, *request,
        InningsToRecording(&parms[1]);
        NumberFromNineToRecording(&parms[2]);)
    SPEECH_LINE(pitcherKinSeason, *request, StrikeoutsToRecording(&parms[1]);)
    }
}

// Says the line, on a copy of the request whose numbers are changed for the recordings.
void PlaySpeechRequest(const SpeechRequest* request)
{
    SpeechRequest line = *request;
    ShiftNumbers(&line);
    switch (request->mEvent) {
    SPEECH_LINE(bunting_ability, line, Speech_bunting_ability(parms[1]);)
    SPEECH_LINE(pitcher_batting, line, Speech_pitcher_batting(parms[1]);)
    SPEECH_LINE(contact_hitter, line, Speech_contact_hitter(parms[1], parms[2]);)
    SPEECH_LINE(success_vrs_left_handers, line, Speech_success_vrs_left_handers(parms[1], parms[2]);)
    SPEECH_LINE(success_vrs_right_handers, line, Speech_success_vrs_right_handers(parms[1], parms[2]);)
    SPEECH_LINE(switch_hitters_best_side, line, Speech_switch_hitters_best_side(parms[1], parms[2]);)
    SPEECH_LINE(batter_accolade, line, Speech_batter_accolade(parms[1], parms[2]);)
    SPEECH_LINE(pitcherStamina, line, Speech_pitcherStamina(parms[1]);)
    SPEECH_LINE(pitcherSize, line, Speech_pitcherSize(parms[1]);)
    SPEECH_LINE(pitcherWinsandLosses, line, Speech_pitcherWinsandLosses(parms[1], parms[2]);)
    SPEECH_LINE(pitcherInningsandAverages, line,
        Speech_pitcherInningsandAverages(parms[1], parms[2], parms[3]);)
    SPEECH_LINE(pitcherKper9Innings, line, Speech_pitcherKper9Innings(parms[1]);)
    SPEECH_LINE(pitcherBBper9innings, line, Speech_pitcherBBper9innings(parms[1]);)
    SPEECH_LINE(pitcherKinSeason, line, Speech_pitcherKinSeason(parms[1]);)
    SPEECH_LINE(cyYoungAward, line, Speech_cyYoungAward(parms[1]);)
    SPEECH_LINE(pitcherArmAngle, line, Speech_pitcherArmAngle(parms[1]);)
    SPEECH_LINE(rolaidsReliefAward, line, Speech_rolaidsReliefAward(parms[1]);)
    SPEECH_LINE(pitchersYearsInLeague, line, Speech_pitchersYearsInLeague(parms[1]);)
    SPEECH_LINE(pitcherNumberofPitches, line, Speech_pitcherNumberofPitches(parms[1]);)
    SPEECH_LINE(pitcherNumberofGoodPitches, line, Speech_pitcherNumberofGoodPitches(parms[1], parms[2]);)
    SPEECH_LINE(mow_pattern_comment, line, Speech_mow_pattern_comment(parms[1]);)
    SPEECH_LINE(temperature_comment, line, Speech_temperature_comment(parms[1]);)
    SPEECH_LINE(firmament_opacity_comment, line, Speech_firmament_opacity_comment(parms[1]);)
    SPEECH_LINE(ARMngArgsDscsnNEjct, line, Speech_ARMngArgsDscsnNEjct();)
    SPEECH_LINE(ARMngArgsDscsnEjct, line, Speech_ARMngArgsDscsnEjct();)
    SPEECH_LINE(ARMngArgsDsgrmNEjct, line, Speech_ARMngArgsDsgrmNEjct();)
    SPEECH_LINE(ARMngArgsDsgrmEjct, line, Speech_ARMngArgsDsgrmEjct();)
    SPEECH_LINE(ARMngArgsFghtNEjct, line, Speech_ARMngArgsFghtNEjct();)
    SPEECH_LINE(ARMngArgsFghtEjct, line, Speech_ARMngArgsFghtEjct();)
    SPEECH_LINE(ARDgtRctMdBstNEjct, line, Speech_ARDgtRctMdBstNEjct();)
    SPEECH_LINE(ARDgtRctMdBstEjct, line, Speech_ARDgtRctMdBstEjct();)
    SPEECH_LINE(ARDgtRctMdPnltyNEjct, line, Speech_ARDgtRctMdPnltyNEjct();)
    SPEECH_LINE(ARDgtRctMdPnltyEjct, line, Speech_ARDgtRctMdPnltyEjct();)
    SPEECH_LINE(Walk_Pitch_was_Corner_strike, line, Speech_Walk_Pitch_was_Corner_strike();)
    SPEECH_LINE(Walk_Pitch_was_High_low_strike, line, Speech_Walk_Pitch_was_High_low_strike();)
    SPEECH_LINE(safe_called_out_cc, line, Speech_safe_called_out_cc();)
    SPEECH_LINE(out_called_safe_cc, line, Speech_out_called_safe_cc();)
    SPEECH_LINE(pitcher_vrs_pitcher_cc, line, Speech_pitcher_vrs_pitcher_cc();)
    SPEECH_LINE(on_deck, line, Speech_on_deck(parms[1], parms[2], parms[3], parms[4]);)
    SPEECH_LINE(milestone, line, Speech_milestone(parms[1], parms[2], parms[3], parms[4], parms[5], parms[6]);)
    SPEECH_LINE(long_at_bat, line, Speech_long_at_bat();)
    SPEECH_LINE(too_many_balls_cc, line, Speech_too_many_balls_cc();)
    SPEECH_LINE(too_many_mistake_pitches_cc, line, Speech_too_many_mistake_pitches_cc();)
    SPEECH_LINE(on_deck_cc, line, Speech_on_deck_cc(parms[1]);)
    SPEECH_LINE(mnyPtchsOfSameType, line,
        Speech_mnyPtchsOfSameType(parms[1], parms[2], parms[3], parms[4], parms[5]);)
    SPEECH_LINE(mnyPtchsOfSameTypePstBall, line,
        Speech_mnyPtchsOfSameTypePstBall(parms[1], parms[2], parms[3], parms[4], parms[5], parms[6],
                                         parms[7]);)
    SPEECH_LINE(mnyPtchsOfSameTypePstStrk, line,
        Speech_mnyPtchsOfSameTypePstStrk(parms[1], parms[2], parms[3], parms[4], parms[5], parms[6],
                                         parms[7], parms[8], parms[9], parms[10], parms[11]);)
    SPEECH_LINE(bean_almost_cc, line, Speech_bean_almost_cc(parms[1]);)
    SPEECH_LINE(foul_cc, line, Speech_foul_cc(parms[1], parms[2], parms[3]);)
    SPEECH_LINE(strike_wcheckswing_cc, line, Speech_strike_wcheckswing_cc();)
    SPEECH_LINE(ball_w_checked_swing, line, Speech_ball_w_checked_swing(parms[1]);)
    SPEECH_LINE(strike_misexecuted_swing_cc, line, Speech_strike_misexecuted_swing_cc();)
    SPEECH_LINE(doubleplay_pre_cc, line, Speech_doubleplay_pre_cc(parms[1]);)
    SPEECH_LINE(scoring_opportunity_cc, line, Speech_scoring_opportunity_cc(parms[1]);)
    SPEECH_LINE(hit_not_cc, line, Speech_hit_not_cc(parms[1], parms[2]);)
    SPEECH_LINE(hit_not_off_bad_pitch_cc, line, Speech_hit_not_off_bad_pitch_cc();)
    SPEECH_LINE(many_balls_cc_catcher, line,
        Speech_many_balls_cc_catcher(parms[1], parms[2], parms[3], parms[4], parms[5]);)
    SPEECH_LINE(many_balls_cc_pitcher, line,
        Speech_many_balls_cc_pitcher(parms[1], parms[2], parms[3], parms[4], parms[5], parms[6], parms[7],
                                     parms[8]);)
    SPEECH_LINE(hit_and_run_pre_cc, line, Speech_hit_and_run_pre_cc(parms[1], parms[2]);)
    SPEECH_LINE(penultimate_inning_cc, line,
        Speech_penultimate_inning_cc(parms[1], parms[2], parms[3], parms[4]);)
    SPEECH_LINE(strikeout_3pitch_cc, line, Speech_strikeout_3pitch_cc(1);)
    SPEECH_LINE(strikeout_on_obvious_ball_cc, line,
        Speech_strikeout_on_obvious_ball_cc(parms[1], parms[2], parms[3], parms[4], parms[5], parms[6]);)
    SPEECH_LINE(strikeouts_in_game, line, Speech_strikeouts_in_game(parms[1], parms[2]);)
    SPEECH_LINE(strikeout_foul_tip, line, Speech_strikeout_foul_tip();)
    SPEECH_LINE(strikeout_3pitch_level_1, line, Speech_strikeout_3pitch_level_1(parms[1], parms[2], parms[3]);)
    SPEECH_LINE(strikeout_from_ahead_cc, line, Speech_strikeout_from_ahead_cc();)
    SPEECH_LINE(strikeout_from_behind_cc, line, Speech_strikeout_from_behind_cc();)
    SPEECH_LINE(strike_missed_bunt, line, Speech_strike_missed_bunt(2);)
    SPEECH_LINE(strike_fouled_bunt_cc, line, Speech_strike_fouled_bunt_cc(parms[1]);)
    SPEECH_LINE(strike_obvious_ball, line, Speech_strike_obvious_ball(parms[1], parms[2], parms[3]);)
    SPEECH_LINE(strike_failed_checkswing, line, Speech_strike_failed_checkswing(parms[1]);)
    SPEECH_LINE(unsuccessful_squeezeplay, line, Speech_unsuccessful_squeezeplay();)
    SPEECH_LINE(strikeout_foul_bunt_cc, line, Speech_strikeout_foul_bunt_cc(parms[1], 2);)
    SPEECH_LINE(strikeout_foul_bunt, line, Speech_strikeout_foul_bunt(parms[1]);)
    SPEECH_LINE(bunt_pre_pitcher_at_bat_cc, line, Speech_bunt_pre_pitcher_at_bat_cc(parms[1], parms[2]);)
    SPEECH_LINE(bunt_unsuccessful_rnr_no_advnc, line,
        Speech_bunt_unsuccessful_rnr_no_advnc(parms[1], parms[2]);)
    SPEECH_LINE(buntUnsuccessfulRnrNoAdvnc_cc, line, Speech_buntUnsuccessfulRnrNoAdvnc_cc(parms[1]);)
    SPEECH_LINE(bunt_pstply, line, Speech_bunt_pstply(parms[1]);)
    SPEECH_LINE(bunt_cc, line, Speech_bunt_cc(parms[1], parms[2]);)
    SPEECH_LINE(bunting_strikeout_cc, line, Speech_bunting_strikeout_cc(parms[1], 2, parms[2]);)
    SPEECH_LINE(penultimate_inning, line, Speech_penultimate_inning(parms[1], parms[2], parms[3], 1);)
    SPEECH_LINE(3rd_out_ends_top_of_inning, line,
        Speech_3rd_out_ends_top_of_inning(parms[1], parms[2], parms[3]);)
    SPEECH_LINE(3rd_out_ends_bttm_of_inning, line,
        Speech_3rd_out_ends_bttm_of_inning(parms[1], parms[2], parms[3], parms[4]);)
    SPEECH_LINE(out_which_forces_extra_innings, line, Speech_out_which_forces_extra_innings();)
    SPEECH_LINE(batter_hits_and_at_bats, line, Speech_batter_hits_and_at_bats(parms[1], parms[2]);)
    SPEECH_LINE(send_runner_cc, line, Speech_send_runner_cc(parms[1], parms[2], parms[3], parms[4], parms[5]);)
    SPEECH_LINE(strikeouts_in_game_batter_cc, line, Speech_strikeouts_in_game_batter_cc(parms[1]);)
    SPEECH_LINE(first_pitch_of_game, line, Speech_first_pitch_of_game();)
    SPEECH_LINE(first_pitch_of_game_strike, line, Speech_first_pitch_of_game_strike();)
    SPEECH_LINE(first_pitch_of_game_ball, line, Speech_first_pitch_of_game_ball();)
    SPEECH_LINE(ball_wcheckswing_cc, line, Speech_ball_wcheckswing_cc();)
    SPEECH_LINE(pitcher_catches_comebacker, line, Speech_pitcher_catches_comebacker(parms[1]);)
    SPEECH_LINE(penultimate_worldSeriesWin, line, Speech_penultimate_worldSeriesWin();)
    SPEECH_LINE(ptcom_stuff_cc, line, Speech_ptcom_stuff_cc();)
    SPEECH_LINE(ptcom_no_stuff_cc, line, Speech_ptcom_no_stuff_cc();)
    }
}

// Empty in this build. It gets the request of an unused line about the batter and the pitcher.
void FillMatchupRequest(SpeechRequest* request)
{
}

// Makes the request one for a virtual event.
void SetVirtualEvent(SpeechRequest* request, VirtualSpeechEvent event)
{
    request->mIsVirtual = 1;
    request->mVirtualEvent = event;
}
