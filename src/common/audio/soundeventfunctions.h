#ifndef UNK_SOUNDEVENTFUNCTIONS_H
#define UNK_SOUNDEVENTFUNCTIONS_H

#include "common/audio/tpeventclasses.h"

// What gSoundEventFunctions calls to start, update and stop the event of each sound. After
// the underscore comes the sound's name in sounds.h.

// Starting a sound starts its event, with the parameters in their order.
inline void* Start_ball_hit_stadium_wall(int* parms)
{
    return new ball_hit_stadium_wall(parms[0], parms[1], parms[2], parms[3]);
}

inline void* Start_backcatcher_catch_pitch(int* parms)
{
    return new backcatcher_catch_pitch(parms[0], parms[1], parms[2]);
}

inline void* Start_pitcher_throw(int* parms)
{
    return new pitcher_throw(parms[0], parms[1], parms[2]);
}

inline void* Start_hit_by_pitch(int* parms)
{
    return new hit_by_pitch(parms[0], parms[1], parms[2]);
}

inline void* Start_ball_bounce(int* parms)
{
    return new ball_bounce(parms[0], parms[1], parms[2]);
}

inline void* Start_reg_throw(int* parms)
{
    return new reg_throw(parms[0], parms[1], parms[2]);
}

inline void* Start_reg_catch(int* parms)
{
    return new reg_catch(parms[0], parms[1], parms[2]);
}

inline void* Start_bat_swing(int* parms)
{
    return new bat_swing(parms[0], parms[1], parms[2]);
}

inline void* Start_collision(int* parms)
{
    return new collision(parms[0], parms[1]);
}

inline void* Start_bat_drop(int* parms)
{
    return new bat_drop(parms[0], parms[1], parms[2]);
}

inline void* Start_bat_bunt(int* parms)
{
    return new bat_bunt(parms[0], parms[1], parms[2]);
}

inline void* Start_bat_hit(int* parms)
{
    return new bat_hit(parms[0], parms[1], parms[2]);
}

inline void* Start_Umpire(int* parms)
{
    return new Umpire(parms[0], parms[1], parms[2]);
}

inline void* Start_bat_break(int* parms)
{
    return new bat_break(parms[0], parms[1]);
}

inline void* Start_slide(int* parms)
{
    return new slide(parms[0], parms[1]);
}

inline void* Start_anticipation(int* parms)
{
    return new anticipation(parms[0]);
}

inline void* Start_full_count(int* parms)
{
    return new full_count(parms[0]);
}

inline void* Start_cheerapls(int* parms)
{
    return new cheerapls(parms[0]);
}

inline void* Start_applause(int* parms)
{
    return new applause(parms[0]);
}

inline void* Start_ohcheers(int* parms)
{
    return new ohcheers(parms[0]);
}

inline void* Start_ohappls(int* parms)
{
    return new ohappls(parms[0]);
}

inline void* Start_ohboos(int* parms)
{
    return new ohboos(parms[0]);
}

inline void* Start_cheer(int* parms)
{
    return new cheer(parms[0]);
}

inline void* Start_boo(int* parms)
{
    return new boo(parms[0]);
}

inline void* Start_oh(int* parms)
{
    return new oh(parms[0]);
}

inline void* Start_cheerapplsSHORT(int* parms)
{
    return new cheerapplsSHORT;
}

inline void* Start_crowds(int* parms)
{
    return new crowds;
}

inline void* Start_crowd_reset(int* parms)
{
    return new crowd_reset;
}

inline void* Start_excited_stay(int* parms)
{
    return new excited_stay;
}

inline void* Start_angry_stay(int* parms)
{
    return new angry_stay;
}

inline void* Start_angry(int* parms)
{
    return new angry;
}

inline void* Start_speech(int* parms)
{
    return new speech;
}

inline void* Start_broadcast_music(int* parms)
{
    return new broadcast_music;
}

inline void* Start_game_start(int* parms)
{
    return new game_start;
}

inline void* Start_batter_dit(int* parms)
{
    return new batter_dit(parms[0]);
}

inline void* Start_batter_ditty_kill(int* parms)
{
    return new batter_ditty_kill;
}

inline void* Start_vendor_generic(int* parms)
{
    return new vendor_generic;
}

inline void* Start_vendor_specific(int* parms)
{
    return new vendor_specific(parms[0]);
}

inline void* Start_vendor_create_ballpark(int* parms)
{
    return new vendor_create_ballpark(parms[0]);
}

inline void* Start_home_batter_ball_pos(int* parms)
{
    return new home_batter_ball_pos;
}

inline void* Start_home_pitcher_ball_neg(int* parms)
{
    return new home_pitcher_ball_neg;
}

inline void* Start_home_batter_walk(int* parms)
{
    return new home_batter_walk;
}

inline void* Start_road_batter_walk(int* parms)
{
    return new road_batter_walk;
}

inline void* Start_home_batter_looking_strikeout(int* parms)
{
    return new home_batter_looking_strikeout;
}

inline void* Start_road_batter_looking_strikeout(int* parms)
{
    return new road_batter_looking_strikeout(parms[0]);
}

inline void* Start_home_reached_base_specific(int* parms)
{
    return new home_reached_base_specific(parms[0]);
}

inline void* Start_home_batter_looking_strike(int* parms)
{
    return new home_batter_looking_strike;
}

inline void* Start_end_of_game_neg_generic(int* parms)
{
    return new end_of_game_neg_generic;
}

inline void* Start_end_of_game_pos_generic(int* parms)
{
    return new end_of_game_pos_generic;
}

inline void* Start_fielding_error(int* parms)
{
    return new fielding_error;
}

inline void* Start_home_spectacular_catch(int* parms)
{
    return new home_spectacular_catch;
}

inline void* Start_home_spectacular_throw(int* parms)
{
    return new home_spectacular_throw;
}

inline void* Start_home_batter_bean(int* parms)
{
    return new home_batter_bean;
}

inline void* Start_road_batter_bean(int* parms)
{
    return new road_batter_bean;
}

inline void* Start_home_batter_general(int* parms)
{
    return new home_batter_general;
}

inline void* Start_home_pitcher_general(int* parms)
{
    return new home_pitcher_general;
}

inline void* Start_home_batter_specific(int* parms)
{
    return new home_batter_specific(parms[0]);
}

inline void* Start_home_homerun(int* parms)
{
    return new home_homerun;
}

inline void* Start_home_team_jeering(int* parms)
{
    return new home_team_jeering;
}

inline void* Start_home_reached_base_general(int* parms)
{
    return new home_reached_base_general;
}

inline void* Start_home_batter_intentional_walk(int* parms)
{
    return new home_batter_intentional_walk;
}

inline void* Start_road_batter_intentional_walk(int* parms)
{
    return new road_batter_intentional_walk;
}

inline void* Start_road_player_injured(int* parms)
{
    return new road_player_injured;
}

inline void* Start_road_batter_strikeout(int* parms)
{
    return new road_batter_strikeout(parms[0]);
}

inline void* Start_road_player_taunting_specific(int* parms)
{
    return new road_player_taunting_specific(parms[0]);
}

inline void* Start_home_batter_nearly_bean(int* parms)
{
    return new home_batter_nearly_bean;
}

inline void* Start_road_batter_nearly_bean(int* parms)
{
    return new road_batter_nearly_bean;
}

inline void* Start_poor_runner(int* parms)
{
    return new poor_runner;
}

inline void* Start_poor_hitter(int* parms)
{
    return new poor_hitter;
}

inline void* Start_poor_fielding(int* parms)
{
    return new poor_fielding;
}

inline void* Start_poor_pitcher(int* parms)
{
    return new poor_pitcher;
}

inline void* Start_home_pitcher_specific(int* parms)
{
    return new home_pitcher_specific(parms[0]);
}

inline void* Start_home_batter_intentional_ball(int* parms)
{
    return new home_batter_intentional_ball;
}

inline void* Start_intentional_ball_generic(int* parms)
{
    return new intentional_ball_generic;
}

inline void* Start_home_run_scored(int* parms)
{
    return new home_run_scored;
}

inline void* Start_road_run_scored(int* parms)
{
    return new road_run_scored;
}

inline void* Start_road_player_general_out(int* parms)
{
    return new road_player_general_out;
}

inline void* Start_road_team_general_out(int* parms)
{
    return new road_team_general_out;
}

inline void* Start_home_attempt_steal(int* parms)
{
    return new home_attempt_steal;
}

inline void* Start_road_attempt_steal(int* parms)
{
    return new road_attempt_steal;
}

inline void* Start_home_batter_swinging_strike(int* parms)
{
    return new home_batter_swinging_strike;
}

inline void* Start_home_subbed_relief(int* parms)
{
    return new home_subbed_relief;
}

inline void* Start_home_subbed_starter_neg(int* parms)
{
    return new home_subbed_starter_neg;
}

inline void* Start_home_subbed_starter(int* parms)
{
    return new home_subbed_starter;
}

inline void* Start_road_subbed_relief(int* parms)
{
    return new road_subbed_relief;
}

inline void* Start_road_subbed_starter(int* parms)
{
    return new road_subbed_starter;
}

inline void* Start_throw_error(int* parms)
{
    return new throw_error;
}

inline void* Start_home_plyr_ump_argue(int* parms)
{
    return new home_plyr_ump_argue;
}

inline void* Start_ump_bad_call_generic(int* parms)
{
    return new ump_bad_call_generic;
}

inline void* Start_pitch_ump_bad_call(int* parms)
{
    return new pitch_ump_bad_call;
}

inline void* Start_road_plyr_ump_argue(int* parms)
{
    return new road_plyr_ump_argue;
}

inline void* Start_wild_pitch_road(int* parms)
{
    return new wild_pitch_road;
}

inline void* Start_wild_pitch_home(int* parms)
{
    return new wild_pitch_home;
}

inline void* Start_road_batter_looking_strike(int* parms)
{
    return new road_batter_looking_strike;
}

inline void* Start_road_homerun(int* parms)
{
    return new road_homerun;
}

inline void* Start_home_player_injured(int* parms)
{
    return new home_player_injured;
}

inline void* Start_road_batter_intentional_ball(int* parms)
{
    return new road_batter_intentional_ball;
}

inline void* Start_mound_visit_home_neg(int* parms)
{
    return new mound_visit_home_neg;
}

inline void* Start_mound_visit_home_pos(int* parms)
{
    return new mound_visit_home_pos;
}

inline void* Start_mound_visit_home_neutral(int* parms)
{
    return new mound_visit_home_neutral;
}

inline void* Start_mound_visit_road_neg(int* parms)
{
    return new mound_visit_road_neg;
}

inline void* Start_mound_visit_road_pos(int* parms)
{
    return new mound_visit_road_pos;
}

inline void* Start_mound_visit_road_neutral(int* parms)
{
    return new mound_visit_road_neutral;
}

inline void* Start_check_swing_home_pos(int* parms)
{
    return new check_swing_home_pos;
}

inline void* Start_check_swing_home_neg(int* parms)
{
    return new check_swing_home_neg;
}

inline void* Start_check_swing_road_pos(int* parms)
{
    return new check_swing_road_pos;
}

inline void* Start_check_swing_road_neg(int* parms)
{
    return new check_swing_road_neg;
}

inline void* Start_ejection_home(int* parms)
{
    return new ejection_home;
}

inline void* Start_ejection_road(int* parms)
{
    return new ejection_road;
}

inline void* Start_warning_home(int* parms)
{
    return new warning_home;
}

inline void* Start_warning_road(int* parms)
{
    return new warning_road;
}

inline void* Start_pickoff_attempt_homebatting(int* parms)
{
    return new pickoff_attempt_homebatting;
}

inline void* Start_pickoff_attempt_roadbatting(int* parms)
{
    return new pickoff_attempt_roadbatting;
}

inline void* Start_doubleplay_homebatting(int* parms)
{
    return new doubleplay_homebatting;
}

inline void* Start_doubleplay_roadbatting(int* parms)
{
    return new doubleplay_roadbatting;
}

inline void* Start_helmet_hit(int* parms)
{
    return new helmet_hit(parms[0], parms[1], parms[2]);
}

inline void* Start_foul_pole(int* parms)
{
    return new foul_pole(parms[0], parms[1], parms[2]);
}

inline void* Start_scorebarup(int* parms)
{
    return new scorebarup(parms[0], parms[1], parms[2]);
}

inline void* Start_scorebardown(int* parms)
{
    return new scorebardown(parms[0], parms[1], parms[2]);
}

inline void* Start_round_passed(int* parms)
{
    return new round_passed;
}

inline void* Start_scorebarappear(int* parms)
{
    return new scorebarappear;
}

inline void* Start_wood_impact(int* parms)
{
    return new wood_impact(parms[0], parms[1], parms[2]);
}

inline void* Start_metal_impact(int* parms)
{
    return new metal_impact(parms[0], parms[1], parms[2]);
}

inline void* Start_chainlinkfence_impact(int* parms)
{
    return new chainlinkfence_impact(parms[0], parms[1], parms[2]);
}

inline void* Start_numbersup(int* parms)
{
    return new numbersup(parms[0]);
}

inline void* Start_numbersdown(int* parms)
{
    return new numbersdown(parms[0]);
}

inline void* Start_numbersred(int* parms)
{
    return new numbersred(parms[0]);
}

inline void* Start_trampoline_impact(int* parms)
{
    return new trampoline_impact(parms[0], parms[1], parms[2]);
}

inline void* Start_lawnmower1(int* parms)
{
    return new lawnmower1(parms[0], parms[1], parms[2]);
}

inline void* Start_lawnmower2(int* parms)
{
    return new lawnmower2(parms[0], parms[1], parms[2]);
}

inline void* Start_lawnmower3(int* parms)
{
    return new lawnmower3(parms[0], parms[1], parms[2]);
}

inline void* Start_reward_sfx(int* parms)
{
    return new reward_sfx(parms[0]);
}

inline void* Start_ambience(int* parms)
{
    return new ambience;
}

inline void* Start_ball_hit_ground(int* parms)
{
    return new ball_hit_ground(parms[0], parms[1], parms[2]);
}

inline void* Start_foul_pole_batmini(int* parms)
{
    return new foul_pole(parms[0], parms[1], parms[2]);
}

inline void* Start_foul_wall(int* parms)
{
    return new foul_wall(parms[0], parms[1], parms[2]);
}

inline void* Start_pitchcount(int* parms)
{
    return new pitchcount;
}

inline void* Start_zone(int* parms)
{
    return new zone;
}

inline void* Start_foulball(int* parms)
{
    return new foulball;
}

inline void* Start_round_failed(int* parms)
{
    return new round_failed;
}

inline void* Start_grid_hit(int* parms)
{
    return new grid_hit;
}

inline void* Start_blocks1_move(int* parms)
{
    return new blocks1_move;
}

inline void* Start_blocks2_move(int* parms)
{
    return new blocks2_move;
}

inline void* Start_wrong_pitch(int* parms)
{
    return new wrong_pitch;
}

inline void* Start_miss_grid(int* parms)
{
    return new miss_grid;
}

inline void* Start_checkpoint(int* parms)
{
    return new checkpoint;
}

inline void* Start_crowd_ambience_pitchmini(int* parms)
{
    return new crowd_ambience_pitchmini;
}

inline void* Start_lowscoreIN(int* parms)
{
    return new lowscoreIN(parms[0]);
}

inline void* Start_hiscore(int* parms)
{
    return new hiscore(parms[0]);
}

inline void* Start_randompen(int* parms)
{
    return new randompen;
}

inline void* Start_timerfive(int* parms)
{
    return new timerfive;
}

inline void* Start_timer(int* parms)
{
    return new timer;
}

// Updating a sound gives its event new parameters. The sounds that have none, or that are over too
// soon to change, do nothing.
inline void Update_ball_hit_stadium_wall(void* instance, int* parms)
{
    ball_hit_stadium_wall* event = (ball_hit_stadium_wall*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->SetParm4(parms[3]);
    event->CommitMemberData();
}

inline void Update_backcatcher_catch_pitch(void* instance, int* parms)
{
    backcatcher_catch_pitch* event = (backcatcher_catch_pitch*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_pitcher_throw(void* instance, int* parms)
{
    pitcher_throw* event = (pitcher_throw*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_hit_by_pitch(void* instance, int* parms)
{
    hit_by_pitch* event = (hit_by_pitch*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_ball_bounce(void* instance, int* parms)
{
    ball_bounce* event = (ball_bounce*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_reg_throw(void* instance, int* parms)
{
    reg_throw* event = (reg_throw*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_reg_catch(void* instance, int* parms)
{
    reg_catch* event = (reg_catch*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_bat_swing(void* instance, int* parms)
{
    bat_swing* event = (bat_swing*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_collision(void* instance, int* parms)
{
    collision* event = (collision*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->CommitMemberData();
}

inline void Update_bat_drop(void* instance, int* parms)
{
    bat_drop* event = (bat_drop*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_bat_bunt(void* instance, int* parms)
{
    bat_bunt* event = (bat_bunt*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_bat_hit(void* instance, int* parms)
{
    bat_hit* event = (bat_hit*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_Umpire(void* instance, int* parms)
{
    Umpire* event = (Umpire*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetCall(parms[2]);
    event->CommitMemberData();
}

inline void Update_bat_break(void* instance, int* parms)
{
    bat_break* event = (bat_break*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->CommitMemberData();
}

inline void Update_slide(void* instance, int* parms)
{
    slide* event = (slide*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->CommitMemberData();
}

inline void Update_anticipation(void* instance, int* parms)
{
    anticipation* event = (anticipation*)instance;
    event->SetFlightTicks(parms[0]);
    event->CommitMemberData();
}

inline void Update_full_count(void* instance, int* parms)
{
    full_count* event = (full_count*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_cheerapls(void* instance, int* parms)
{
    cheerapls* event = (cheerapls*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_applause(void* instance, int* parms)
{
    applause* event = (applause*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_ohcheers(void* instance, int* parms)
{
    ohcheers* event = (ohcheers*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_ohappls(void* instance, int* parms)
{
    ohappls* event = (ohappls*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_ohboos(void* instance, int* parms)
{
    ohboos* event = (ohboos*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_cheer(void* instance, int* parms)
{
    cheer* event = (cheer*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_boo(void* instance, int* parms)
{
    boo* event = (boo*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_oh(void* instance, int* parms)
{
    oh* event = (oh*)instance;
    event->SetStrength(parms[0]);
    event->CommitMemberData();
}

inline void Update_cheerapplsSHORT(void* instance, int* parms)
{
}

inline void Update_crowds(void* instance, int* parms)
{
}

inline void Update_crowd_reset(void* instance, int* parms)
{
}

inline void Update_excited_stay(void* instance, int* parms)
{
}

inline void Update_angry_stay(void* instance, int* parms)
{
}

inline void Update_angry(void* instance, int* parms)
{
}

inline void Update_speech(void* instance, int* parms)
{
}

inline void Update_broadcast_music(void* instance, int* parms)
{
}

inline void Update_game_start(void* instance, int* parms)
{
}

inline void Update_batter_dit(void* instance, int* parms)
{
}

inline void Update_batter_ditty_kill(void* instance, int* parms)
{
}

inline void Update_vendor_generic(void* instance, int* parms)
{
}

inline void Update_vendor_specific(void* instance, int* parms)
{
}

inline void Update_vendor_create_ballpark(void* instance, int* parms)
{
}

inline void Update_home_batter_ball_pos(void* instance, int* parms)
{
}

inline void Update_home_pitcher_ball_neg(void* instance, int* parms)
{
}

inline void Update_home_batter_walk(void* instance, int* parms)
{
}

inline void Update_road_batter_walk(void* instance, int* parms)
{
}

inline void Update_home_batter_looking_strikeout(void* instance, int* parms)
{
}

inline void Update_road_batter_looking_strikeout(void* instance, int* parms)
{
}

inline void Update_home_reached_base_specific(void* instance, int* parms)
{
}

inline void Update_home_batter_looking_strike(void* instance, int* parms)
{
}

inline void Update_end_of_game_neg_generic(void* instance, int* parms)
{
}

inline void Update_end_of_game_pos_generic(void* instance, int* parms)
{
}

inline void Update_fielding_error(void* instance, int* parms)
{
}

inline void Update_home_spectacular_catch(void* instance, int* parms)
{
}

inline void Update_home_spectacular_throw(void* instance, int* parms)
{
}

inline void Update_home_batter_bean(void* instance, int* parms)
{
}

inline void Update_road_batter_bean(void* instance, int* parms)
{
}

inline void Update_home_batter_general(void* instance, int* parms)
{
}

inline void Update_home_pitcher_general(void* instance, int* parms)
{
}

inline void Update_home_batter_specific(void* instance, int* parms)
{
}

inline void Update_home_homerun(void* instance, int* parms)
{
}

inline void Update_home_team_jeering(void* instance, int* parms)
{
}

inline void Update_home_reached_base_general(void* instance, int* parms)
{
}

inline void Update_home_batter_intentional_walk(void* instance, int* parms)
{
}

inline void Update_road_batter_intentional_walk(void* instance, int* parms)
{
}

inline void Update_road_player_injured(void* instance, int* parms)
{
}

inline void Update_road_batter_strikeout(void* instance, int* parms)
{
}

inline void Update_road_player_taunting_specific(void* instance, int* parms)
{
}

inline void Update_home_batter_nearly_bean(void* instance, int* parms)
{
}

inline void Update_road_batter_nearly_bean(void* instance, int* parms)
{
}

inline void Update_poor_runner(void* instance, int* parms)
{
}

inline void Update_poor_hitter(void* instance, int* parms)
{
}

inline void Update_poor_fielding(void* instance, int* parms)
{
}

inline void Update_poor_pitcher(void* instance, int* parms)
{
}

inline void Update_home_pitcher_specific(void* instance, int* parms)
{
}

inline void Update_home_batter_intentional_ball(void* instance, int* parms)
{
}

inline void Update_intentional_ball_generic(void* instance, int* parms)
{
}

inline void Update_home_run_scored(void* instance, int* parms)
{
}

inline void Update_road_run_scored(void* instance, int* parms)
{
}

inline void Update_road_player_general_out(void* instance, int* parms)
{
}

inline void Update_road_team_general_out(void* instance, int* parms)
{
}

inline void Update_home_attempt_steal(void* instance, int* parms)
{
}

inline void Update_road_attempt_steal(void* instance, int* parms)
{
}

inline void Update_home_batter_swinging_strike(void* instance, int* parms)
{
}

inline void Update_home_subbed_relief(void* instance, int* parms)
{
}

inline void Update_home_subbed_starter_neg(void* instance, int* parms)
{
}

inline void Update_home_subbed_starter(void* instance, int* parms)
{
}

inline void Update_road_subbed_relief(void* instance, int* parms)
{
}

inline void Update_road_subbed_starter(void* instance, int* parms)
{
}

inline void Update_throw_error(void* instance, int* parms)
{
}

inline void Update_home_plyr_ump_argue(void* instance, int* parms)
{
}

inline void Update_ump_bad_call_generic(void* instance, int* parms)
{
}

inline void Update_pitch_ump_bad_call(void* instance, int* parms)
{
}

inline void Update_road_plyr_ump_argue(void* instance, int* parms)
{
}

inline void Update_wild_pitch_road(void* instance, int* parms)
{
}

inline void Update_wild_pitch_home(void* instance, int* parms)
{
}

inline void Update_road_batter_looking_strike(void* instance, int* parms)
{
}

inline void Update_road_homerun(void* instance, int* parms)
{
}

inline void Update_home_player_injured(void* instance, int* parms)
{
}

inline void Update_road_batter_intentional_ball(void* instance, int* parms)
{
}

inline void Update_mound_visit_home_neg(void* instance, int* parms)
{
}

inline void Update_mound_visit_home_pos(void* instance, int* parms)
{
}

inline void Update_mound_visit_home_neutral(void* instance, int* parms)
{
}

inline void Update_mound_visit_road_neg(void* instance, int* parms)
{
}

inline void Update_mound_visit_road_pos(void* instance, int* parms)
{
}

inline void Update_mound_visit_road_neutral(void* instance, int* parms)
{
}

inline void Update_check_swing_home_pos(void* instance, int* parms)
{
}

inline void Update_check_swing_home_neg(void* instance, int* parms)
{
}

inline void Update_check_swing_road_pos(void* instance, int* parms)
{
}

inline void Update_check_swing_road_neg(void* instance, int* parms)
{
}

inline void Update_ejection_home(void* instance, int* parms)
{
}

inline void Update_ejection_road(void* instance, int* parms)
{
}

inline void Update_warning_home(void* instance, int* parms)
{
}

inline void Update_warning_road(void* instance, int* parms)
{
}

inline void Update_pickoff_attempt_homebatting(void* instance, int* parms)
{
}

inline void Update_pickoff_attempt_roadbatting(void* instance, int* parms)
{
}

inline void Update_doubleplay_homebatting(void* instance, int* parms)
{
}

inline void Update_doubleplay_roadbatting(void* instance, int* parms)
{
}

inline void Update_wood_impact(void* instance, int* parms)
{
}

inline void Update_metal_impact(void* instance, int* parms)
{
}

inline void Update_chainlinkfence_impact(void* instance, int* parms)
{
}

inline void Update_trampoline_impact(void* instance, int* parms)
{
}

inline void Update_ambience(void* instance, int* parms)
{
}

inline void Update_blocks1_move(void* instance, int* parms)
{
}

inline void Update_blocks2_move(void* instance, int* parms)
{
}

inline void Update_wrong_pitch(void* instance, int* parms)
{
}

inline void Update_miss_grid(void* instance, int* parms)
{
}

inline void Update_checkpoint(void* instance, int* parms)
{
}

inline void Update_crowd_ambience_pitchmini(void* instance, int* parms)
{
}

inline void Update_grid_hit(void* instance, int* parms)
{
}

inline void Update_reward_sfx(void* instance, int* parms)
{
}

inline void Update_scorebarup(void* instance, int* parms)
{
}

inline void Update_scorebardown(void* instance, int* parms)
{
}

inline void Update_timer(void* instance, int* parms)
{
}

inline void Update_lowscoreIN(void* instance, int* parms)
{
}

inline void Update_hiscore(void* instance, int* parms)
{
}

inline void Update_randompen(void* instance, int* parms)
{
}

inline void Update_timerfive(void* instance, int* parms)
{
}

inline void Update_foul_pole_batmini(void* instance, int* parms)
{
}

inline void Update_foul_wall(void* instance, int* parms)
{
}

inline void Update_round_passed(void* instance, int* parms)
{
}

inline void Update_scorebarappear(void* instance, int* parms)
{
}

inline void Update_pitchcount(void* instance, int* parms)
{
}

inline void Update_zone(void* instance, int* parms)
{
}

inline void Update_foulball(void* instance, int* parms)
{
}

inline void Update_round_failed(void* instance, int* parms)
{
}

inline void Update_ball_hit_ground(void* instance, int* parms)
{
}

inline void Update_helmet_hit(void* instance, int* parms)
{
}

inline void Update_foul_pole(void* instance, int* parms)
{
}

inline void Update_numbersup(void* instance, int* parms)
{
    numbersup* event = (numbersup*)instance;
    event->SetParm1(parms[0]);
    event->CommitMemberData();
}

inline void Update_numbersdown(void* instance, int* parms)
{
    numbersdown* event = (numbersdown*)instance;
    event->SetParm1(parms[0]);
    event->CommitMemberData();
}

inline void Update_numbersred(void* instance, int* parms)
{
    numbersred* event = (numbersred*)instance;
    event->SetParm1(parms[0]);
    event->CommitMemberData();
}

inline void Update_lawnmower1(void* instance, int* parms)
{
    lawnmower1* event = (lawnmower1*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_lawnmower2(void* instance, int* parms)
{
    lawnmower2* event = (lawnmower2*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

inline void Update_lawnmower3(void* instance, int* parms)
{
    lawnmower3* event = (lawnmower3*)instance;
    event->SetDistance(parms[0]);
    event->SetAngle(parms[1]);
    event->SetSpeed(parms[2]);
    event->CommitMemberData();
}

// Stopping a sound ends its event if nothing but the game still holds it, or if it is forced to.
inline int Stop_ball_hit_stadium_wall(void** instance, int force)
{
    ball_hit_stadium_wall* event = (ball_hit_stadium_wall*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_backcatcher_catch_pitch(void** instance, int force)
{
    backcatcher_catch_pitch* event = (backcatcher_catch_pitch*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_pitcher_throw(void** instance, int force)
{
    pitcher_throw* event = (pitcher_throw*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_hit_by_pitch(void** instance, int force)
{
    hit_by_pitch* event = (hit_by_pitch*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ball_bounce(void** instance, int force)
{
    ball_bounce* event = (ball_bounce*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_reg_throw(void** instance, int force)
{
    reg_throw* event = (reg_throw*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_reg_catch(void** instance, int force)
{
    reg_catch* event = (reg_catch*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_bat_swing(void** instance, int force)
{
    bat_swing* event = (bat_swing*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_collision(void** instance, int force)
{
    collision* event = (collision*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_bat_drop(void** instance, int force)
{
    bat_drop* event = (bat_drop*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_bat_bunt(void** instance, int force)
{
    bat_bunt* event = (bat_bunt*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_bat_hit(void** instance, int force)
{
    bat_hit* event = (bat_hit*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_Umpire(void** instance, int force)
{
    Umpire* event = (Umpire*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_bat_break(void** instance, int force)
{
    bat_break* event = (bat_break*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_slide(void** instance, int force)
{
    slide* event = (slide*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_anticipation(void** instance, int force)
{
    anticipation* event = (anticipation*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_full_count(void** instance, int force)
{
    full_count* event = (full_count*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_cheerapls(void** instance, int force)
{
    cheerapls* event = (cheerapls*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_applause(void** instance, int force)
{
    applause* event = (applause*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ohcheers(void** instance, int force)
{
    ohcheers* event = (ohcheers*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ohappls(void** instance, int force)
{
    ohappls* event = (ohappls*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ohboos(void** instance, int force)
{
    ohboos* event = (ohboos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_cheer(void** instance, int force)
{
    cheer* event = (cheer*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_boo(void** instance, int force)
{
    boo* event = (boo*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_oh(void** instance, int force)
{
    oh* event = (oh*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_cheerapplsSHORT(void** instance, int force)
{
    cheerapplsSHORT* event = (cheerapplsSHORT*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_crowd_reset(void** instance, int force)
{
    crowd_reset* event = (crowd_reset*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_excited_stay(void** instance, int force)
{
    excited_stay* event = (excited_stay*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_angry_stay(void** instance, int force)
{
    angry_stay* event = (angry_stay*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_crowds(void** instance, int force)
{
    crowds* event = (crowds*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_angry(void** instance, int force)
{
    angry* event = (angry*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_speech(void** instance, int force)
{
    speech* event = (speech*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_broadcast_music(void** instance, int force)
{
    broadcast_music* event = (broadcast_music*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_game_start(void** instance, int force)
{
    game_start* event = (game_start*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_batter_dit(void** instance, int force)
{
    batter_dit* event = (batter_dit*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_batter_ditty_kill(void** instance, int force)
{
    batter_ditty_kill* event = (batter_ditty_kill*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_vendor_generic(void** instance, int force)
{
    vendor_generic* event = (vendor_generic*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_vendor_specific(void** instance, int force)
{
    vendor_specific* event = (vendor_specific*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_vendor_create_ballpark(void** instance, int force)
{
    vendor_create_ballpark* event = (vendor_create_ballpark*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_ball_pos(void** instance, int force)
{
    home_batter_ball_pos* event = (home_batter_ball_pos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_pitcher_ball_neg(void** instance, int force)
{
    home_pitcher_ball_neg* event = (home_pitcher_ball_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_walk(void** instance, int force)
{
    home_batter_walk* event = (home_batter_walk*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_walk(void** instance, int force)
{
    road_batter_walk* event = (road_batter_walk*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_looking_strikeout(void** instance, int force)
{
    home_batter_looking_strikeout* event = (home_batter_looking_strikeout*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_looking_strikeout(void** instance, int force)
{
    road_batter_looking_strikeout* event = (road_batter_looking_strikeout*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_reached_base_specific(void** instance, int force)
{
    home_reached_base_specific* event = (home_reached_base_specific*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_looking_strike(void** instance, int force)
{
    home_batter_looking_strike* event = (home_batter_looking_strike*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_end_of_game_neg_generic(void** instance, int force)
{
    end_of_game_neg_generic* event = (end_of_game_neg_generic*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_end_of_game_pos_generic(void** instance, int force)
{
    end_of_game_pos_generic* event = (end_of_game_pos_generic*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_fielding_error(void** instance, int force)
{
    fielding_error* event = (fielding_error*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_spectacular_catch(void** instance, int force)
{
    home_spectacular_catch* event = (home_spectacular_catch*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_spectacular_throw(void** instance, int force)
{
    home_spectacular_throw* event = (home_spectacular_throw*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_bean(void** instance, int force)
{
    home_batter_bean* event = (home_batter_bean*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_bean(void** instance, int force)
{
    road_batter_bean* event = (road_batter_bean*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_general(void** instance, int force)
{
    home_batter_general* event = (home_batter_general*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_pitcher_general(void** instance, int force)
{
    home_pitcher_general* event = (home_pitcher_general*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_specific(void** instance, int force)
{
    home_batter_specific* event = (home_batter_specific*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_homerun(void** instance, int force)
{
    home_homerun* event = (home_homerun*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_team_jeering(void** instance, int force)
{
    home_team_jeering* event = (home_team_jeering*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_reached_base_general(void** instance, int force)
{
    home_reached_base_general* event = (home_reached_base_general*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_intentional_walk(void** instance, int force)
{
    home_batter_intentional_walk* event = (home_batter_intentional_walk*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_intentional_walk(void** instance, int force)
{
    road_batter_intentional_walk* event = (road_batter_intentional_walk*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_player_injured(void** instance, int force)
{
    road_player_injured* event = (road_player_injured*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_strikeout(void** instance, int force)
{
    road_batter_strikeout* event = (road_batter_strikeout*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_player_taunting_specific(void** instance, int force)
{
    road_player_taunting_specific* event = (road_player_taunting_specific*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_nearly_bean(void** instance, int force)
{
    home_batter_nearly_bean* event = (home_batter_nearly_bean*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_nearly_bean(void** instance, int force)
{
    road_batter_nearly_bean* event = (road_batter_nearly_bean*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_poor_runner(void** instance, int force)
{
    poor_runner* event = (poor_runner*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_poor_hitter(void** instance, int force)
{
    poor_hitter* event = (poor_hitter*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_poor_fielding(void** instance, int force)
{
    poor_fielding* event = (poor_fielding*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_poor_pitcher(void** instance, int force)
{
    poor_pitcher* event = (poor_pitcher*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_pitcher_specific(void** instance, int force)
{
    home_pitcher_specific* event = (home_pitcher_specific*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_intentional_ball(void** instance, int force)
{
    home_batter_intentional_ball* event = (home_batter_intentional_ball*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_intentional_ball_generic(void** instance, int force)
{
    intentional_ball_generic* event = (intentional_ball_generic*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_run_scored(void** instance, int force)
{
    home_run_scored* event = (home_run_scored*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_run_scored(void** instance, int force)
{
    road_run_scored* event = (road_run_scored*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_player_general_out(void** instance, int force)
{
    road_player_general_out* event = (road_player_general_out*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_team_general_out(void** instance, int force)
{
    road_team_general_out* event = (road_team_general_out*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_attempt_steal(void** instance, int force)
{
    home_attempt_steal* event = (home_attempt_steal*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_attempt_steal(void** instance, int force)
{
    road_attempt_steal* event = (road_attempt_steal*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_batter_swinging_strike(void** instance, int force)
{
    home_batter_swinging_strike* event = (home_batter_swinging_strike*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_subbed_relief(void** instance, int force)
{
    home_subbed_relief* event = (home_subbed_relief*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_subbed_starter_neg(void** instance, int force)
{
    home_subbed_starter_neg* event = (home_subbed_starter_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_subbed_starter(void** instance, int force)
{
    home_subbed_starter* event = (home_subbed_starter*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_subbed_relief(void** instance, int force)
{
    road_subbed_relief* event = (road_subbed_relief*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_subbed_starter(void** instance, int force)
{
    road_subbed_starter* event = (road_subbed_starter*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_throw_error(void** instance, int force)
{
    throw_error* event = (throw_error*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_plyr_ump_argue(void** instance, int force)
{
    home_plyr_ump_argue* event = (home_plyr_ump_argue*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ump_bad_call_generic(void** instance, int force)
{
    ump_bad_call_generic* event = (ump_bad_call_generic*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_pitch_ump_bad_call(void** instance, int force)
{
    pitch_ump_bad_call* event = (pitch_ump_bad_call*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_plyr_ump_argue(void** instance, int force)
{
    road_plyr_ump_argue* event = (road_plyr_ump_argue*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_wild_pitch_road(void** instance, int force)
{
    wild_pitch_road* event = (wild_pitch_road*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_wild_pitch_home(void** instance, int force)
{
    wild_pitch_home* event = (wild_pitch_home*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_looking_strike(void** instance, int force)
{
    road_batter_looking_strike* event = (road_batter_looking_strike*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_homerun(void** instance, int force)
{
    road_homerun* event = (road_homerun*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_home_player_injured(void** instance, int force)
{
    home_player_injured* event = (home_player_injured*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_road_batter_intentional_ball(void** instance, int force)
{
    road_batter_intentional_ball* event = (road_batter_intentional_ball*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_home_neg(void** instance, int force)
{
    mound_visit_home_neg* event = (mound_visit_home_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_home_pos(void** instance, int force)
{
    mound_visit_home_pos* event = (mound_visit_home_pos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_home_neutral(void** instance, int force)
{
    mound_visit_home_neutral* event = (mound_visit_home_neutral*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_road_neg(void** instance, int force)
{
    mound_visit_road_neg* event = (mound_visit_road_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_road_pos(void** instance, int force)
{
    mound_visit_road_pos* event = (mound_visit_road_pos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_mound_visit_road_neutral(void** instance, int force)
{
    mound_visit_road_neutral* event = (mound_visit_road_neutral*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_check_swing_home_pos(void** instance, int force)
{
    check_swing_home_pos* event = (check_swing_home_pos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_check_swing_home_neg(void** instance, int force)
{
    check_swing_home_neg* event = (check_swing_home_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_check_swing_road_pos(void** instance, int force)
{
    check_swing_road_pos* event = (check_swing_road_pos*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_check_swing_road_neg(void** instance, int force)
{
    check_swing_road_neg* event = (check_swing_road_neg*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ejection_home(void** instance, int force)
{
    ejection_home* event = (ejection_home*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ejection_road(void** instance, int force)
{
    ejection_road* event = (ejection_road*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_warning_home(void** instance, int force)
{
    warning_home* event = (warning_home*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_warning_road(void** instance, int force)
{
    warning_road* event = (warning_road*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_pickoff_attempt_homebatting(void** instance, int force)
{
    pickoff_attempt_homebatting* event = (pickoff_attempt_homebatting*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_pickoff_attempt_roadbatting(void** instance, int force)
{
    pickoff_attempt_roadbatting* event = (pickoff_attempt_roadbatting*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_doubleplay_homebatting(void** instance, int force)
{
    doubleplay_homebatting* event = (doubleplay_homebatting*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_doubleplay_roadbatting(void** instance, int force)
{
    doubleplay_roadbatting* event = (doubleplay_roadbatting*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_metal_impact(void** instance, int force)
{
    metal_impact* event = (metal_impact*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_wood_impact(void** instance, int force)
{
    wood_impact* event = (wood_impact*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_chainlinkfence_impact(void** instance, int force)
{
    chainlinkfence_impact* event = (chainlinkfence_impact*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_numbersup(void** instance, int force)
{
    numbersup* event = (numbersup*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_numbersred(void** instance, int force)
{
    numbersred* event = (numbersred*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_numbersdown(void** instance, int force)
{
    numbersdown* event = (numbersdown*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_trampoline_impact(void** instance, int force)
{
    trampoline_impact* event = (trampoline_impact*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_lawnmower1(void** instance, int force)
{
    lawnmower1* event = (lawnmower1*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_lawnmower2(void** instance, int force)
{
    lawnmower2* event = (lawnmower2*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_lawnmower3(void** instance, int force)
{
    lawnmower3* event = (lawnmower3*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_reward_sfx(void** instance, int force)
{
    reward_sfx* event = (reward_sfx*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ambience(void** instance, int force)
{
    ambience* event = (ambience*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_ball_hit_ground(void** instance, int force)
{
    ball_hit_ground* event = (ball_hit_ground*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_helmet_hit(void** instance, int force)
{
    helmet_hit* event = (helmet_hit*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_foul_pole(void** instance, int force)
{
    foul_pole* event = (foul_pole*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_scorebarup(void** instance, int force)
{
    scorebarup* event = (scorebarup*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_scorebardown(void** instance, int force)
{
    scorebardown* event = (scorebardown*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_timer(void** instance, int force)
{
    timer* event = (timer*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_grid_hit(void** instance, int force)
{
    grid_hit* event = (grid_hit*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_blocks1_move(void** instance, int force)
{
    blocks1_move* event = (blocks1_move*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_blocks2_move(void** instance, int force)
{
    blocks2_move* event = (blocks2_move*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_wrong_pitch(void** instance, int force)
{
    wrong_pitch* event = (wrong_pitch*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_miss_grid(void** instance, int force)
{
    miss_grid* event = (miss_grid*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_checkpoint(void** instance, int force)
{
    checkpoint* event = (checkpoint*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_crowd_ambience_pitchmini(void** instance, int force)
{
    crowd_ambience_pitchmini* event = (crowd_ambience_pitchmini*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_lowscoreIN(void** instance, int force)
{
    lowscoreIN* event = (lowscoreIN*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_hiscore(void** instance, int force)
{
    hiscore* event = (hiscore*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_randompen(void** instance, int force)
{
    randompen* event = (randompen*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_timerfive(void** instance, int force)
{
    timerfive* event = (timerfive*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_foul_pole_batmini(void** instance, int force)
{
    foul_pole* event = (foul_pole*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_foul_wall(void** instance, int force)
{
    foul_wall* event = (foul_wall*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_round_passed(void** instance, int force)
{
    round_passed* event = (round_passed*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_scorebarappear(void** instance, int force)
{
    scorebarappear* event = (scorebarappear*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_pitchcount(void** instance, int force)
{
    pitchcount* event = (pitchcount*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_zone(void** instance, int force)
{
    zone* event = (zone*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_foulball(void** instance, int force)
{
    foulball* event = (foulball*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

inline int Stop_round_failed(void** instance, int force)
{
    round_failed* event = (round_failed*)*instance;
    if (event->GetRefCount() <= 1 || force == 1) {
        delete event;
        *instance = 0;
        return 1;
    }
    return 0;
}

#endif
