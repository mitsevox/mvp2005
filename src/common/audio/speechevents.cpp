// One function per spoken line: each queues its event with the speech library, along with the
// parameters that choose between the line's recordings. They are in the order of the event ids
// in each speech database. The file's name is ours.
#include "common/audio/speechevents.h"

// Database 0 holds the commentary. Its events are also added to the event history.

int Speech_wild_pitch(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_wild_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 36), 1, parm1);
}

int Speech_pitch_intro_level_1(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_pitch_intro_level_1);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 44), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_bunt(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 48), 2, parm1, parm2);
}

int Speech_tagup(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_tagup);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 95), 1, parm1);
}

int Speech_safe_call(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_safe_call);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 106), 2, parm1, parm2);
}

int Speech_pickoff_attempt(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_pickoff_attempt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 115), 4, parm1, parm2, parm3, parm4);
}

int Speech_dropped_ball()
{
    RecordSpeechEvent(SPEECH_EVENT_dropped_ball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 117), 0);
}

int Speech_excessive_pickoff_attempt(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_excessive_pickoff_attempt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 129), 1, parm1);
}

int Speech_putout_unsucessful(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_putout_unsucessful);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 132), 1, parm1);
}

int Speech_runscore()
{
    RecordSpeechEvent(SPEECH_EVENT_runscore);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 133), 0);
}

int Speech_collision_runner_safe_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_collision_runner_safe_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 134), 1, parm1);
}

int Speech_single_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                     int parm8, int parm9, int parm10, int parm11, int parm12, int parm13,
                     int parm14, int parm15, int parm16)
{
    RecordSpeechEvent(SPEECH_EVENT_single_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 263), 16, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12, parm13, parm14, parm15,
                        parm16);
}

int Speech_hr_inside_park_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hr_inside_park_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 264), 2, parm1, parm2);
}

int Speech_hr_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                 int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_hr_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 265), 8, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7, parm8);
}

int Speech_tripleplay_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_tripleplay_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 276), 0);
}

int Speech_catch_for_out_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 365), 4, parm1, parm2, parm3, parm4);
}

int Speech_runscore_bb()
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_bb);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 388), 0);
}

int Speech_runscore_go_ahead(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_go_ahead);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 389), 1, parm1);
}

int Speech_runscore_tie()
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_tie);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 390), 0);
}

int Speech_multi_runner_tagup()
{
    RecordSpeechEvent(SPEECH_EVENT_multi_runner_tagup);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 393), 0);
}

int Speech_hr_inside_park(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_hr_inside_park);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 422), 1, parm1);
}

int Speech_7th_inning_stretch()
{
    RecordSpeechEvent(SPEECH_EVENT_7th_inning_stretch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 446), 0);
}

int Speech_throw_misses_fielder(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_throw_misses_fielder);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 447), 1, parm1);
}

int Speech_pitchout()
{
    RecordSpeechEvent(SPEECH_EVENT_pitchout);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 453), 0);
}

int Speech_strike_level_1_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                  int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_level_1_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 464), 8, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7, parm8);
}

int Speech_hr_back_to_back_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_hr_back_to_back_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 467), 1, parm1);
}

int Speech_final_score(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_final_score);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 505), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_single_rbi(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_single_rbi);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 514), 2, parm1, parm2);
}

int Speech_double_rbi(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_double_rbi);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 515), 2, parm1, parm2);
}

int Speech_triple(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_triple);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 516), 4, parm1, parm2, parm3, parm4);
}

int Speech_runs_allowed_stat(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_runs_allowed_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 556), 3, parm1, parm2, parm3);
}

int Speech_strikeouts_in_game(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeouts_in_game);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 559), 2, parm1, parm2);
}

int Speech_hit_for_cycle_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_for_cycle_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 569), 0);
}

int Speech_team_in_first_place_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_team_in_first_place_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 574), 0);
}

int Speech_strikeout_on_obvious_ball_cc(int parm1, int parm2, int parm3, int parm4, int parm5,
                                        int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_on_obvious_ball_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 622), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_sngl(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_sngl);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 671), 7, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7);
}

int Speech_error(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_error);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 678), 2, parm1, parm2);
}

int Speech_ball_level_1_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                int parm7, int parm8, int parm9)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_level_1_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 683), 9, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7, parm8, parm9);
}

int Speech_bean(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bean);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 685), 2, parm1, parm2);
}

int Speech_walk(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_walk);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 690), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_walk_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 692), 4, parm1, parm2, parm3, parm4);
}

int Speech_double_groundrule_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_double_groundrule_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 714), 0);
}

int Speech_error_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_error_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 717), 1, parm1);
}

int Speech_steal_attempt(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_steal_attempt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 748), 2, parm1, parm2);
}

int Speech_hit_catchable(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_catchable);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 756), 4, parm1, parm2, parm3, parm4);
}

int Speech_score_team_leads(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                            int parm7, int parm8, int parm9)
{
    RecordSpeechEvent(SPEECH_EVENT_score_team_leads);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 768), 9, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7, parm8, parm9);
}

int Speech_tagged_out(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_tagged_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 771), 3, parm1, parm2, parm3);
}

int Speech_picked_off(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_picked_off);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 772), 1, parm1);
}

int Speech_force_out(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_force_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 775), 2, parm1, parm2);
}

int Speech_tagged_out_in_rundown()
{
    RecordSpeechEvent(SPEECH_EVENT_tagged_out_in_rundown);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 776), 0);
}

int Speech_doubleplay(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_doubleplay);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 777), 1, parm1);
}

int Speech_tripleplay()
{
    RecordSpeechEvent(SPEECH_EVENT_tripleplay);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 778), 0);
}

int Speech_3_outs_in_row(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_3_outs_in_row);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 779), 1, parm1);
}

int Speech_catch_for_out(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 780), 3, parm1, parm2, parm3);
}

int Speech_catch_for_out_difficult(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_difficult);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 784), 4, parm1, parm2, parm3, parm4);
}

int Speech_final_out(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_final_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 785), 4, parm1, parm2, parm3, parm4);
}

int Speech_penultimate_out(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_penultimate_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 786), 1, parm1);
}

int Speech_out_which_forces_extra_innings()
{
    RecordSpeechEvent(SPEECH_EVENT_out_which_forces_extra_innings);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 787), 0);
}

int Speech_3rd_out_ends_top_of_inning(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_3rd_out_ends_top_of_inning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 788), 3, parm1, parm2, parm3);
}

int Speech_3rd_out_ends_bttm_of_inning(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_3rd_out_ends_bttm_of_inning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 789), 4, parm1, parm2, parm3, parm4);
}

int Speech_walk_intentional()
{
    RecordSpeechEvent(SPEECH_EVENT_walk_intentional);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 790), 0);
}

int Speech_walk_4_pitch()
{
    RecordSpeechEvent(SPEECH_EVENT_walk_4_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 791), 0);
}

int Speech_walk_intentional_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_intentional_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 793), 1, parm1);
}

int Speech_triple_rbi(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_triple_rbi);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 796), 2, parm1, parm2);
}

int Speech_double(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_double);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 798), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_throw_catcher_to_base(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_throw_catcher_to_base);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 813), 4, parm1, parm2, parm3, parm4);
}

int Speech_hit_uncatchable(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_uncatchable);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 817), 1, parm1);
}

int Speech_foul_obvious(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_obvious);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 818), 4, parm1, parm2, parm3, parm4);
}

int Speech_ball_lands_fair(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_lands_fair);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 819), 1, parm1);
}

int Speech_strikeout_foul_bunt(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_foul_bunt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 830), 1, parm1);
}

int Speech_steal_attempt_2_runners()
{
    RecordSpeechEvent(SPEECH_EVENT_steal_attempt_2_runners);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 831), 0);
}

int Speech_safe_call_excited(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_safe_call_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 832), 1, parm1);
}

int Speech_runscore_2nd_or_3rd_in_play(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_2nd_or_3rd_in_play);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 834), 1, parm1);
}

int Speech_doubleplay_excited()
{
    RecordSpeechEvent(SPEECH_EVENT_doubleplay_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 835), 0);
}

int Speech_tagged_out_excited(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_tagged_out_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 837), 1, parm1);
}

int Speech_force_out_excited(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_force_out_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 838), 1, parm1);
}

int Speech_picked_off_excited(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_picked_off_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 839), 1, parm1);
}

int Speech_fielders_choice()
{
    RecordSpeechEvent(SPEECH_EVENT_fielders_choice);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 840), 0);
}

int Speech_putout_easy()
{
    RecordSpeechEvent(SPEECH_EVENT_putout_easy);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 841), 0);
}

int Speech_putout_difficult()
{
    RecordSpeechEvent(SPEECH_EVENT_putout_difficult);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 842), 0);
}

int Speech_double_groundrule(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_double_groundrule);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 844), 1, parm1);
}

int Speech_single_infield(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_single_infield);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 845), 4, parm1, parm2, parm3, parm4);
}

int Speech_hr(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hr);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 846), 2, parm1, parm2);
}

int Speech_foul_pop(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_pop);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 848), 1, parm1);
}

int Speech_hr_obvious()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_obvious);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 849), 0);
}

int Speech_hit_uncatchable_excited(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_uncatchable_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 851), 1, parm1);
}

int Speech_hit_catchable_excited(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_catchable_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 852), 2, parm1, parm2);
}

int Speech_hit_potential_hr(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_potential_hr);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 854), 2, parm1, parm2);
}

int Speech_hit_potential_hr_foul()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_potential_hr_foul);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 855), 0);
}

int Speech_double_excited(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_double_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 856), 3, parm1, parm2, parm3);
}

int Speech_single_excited()
{
    RecordSpeechEvent(SPEECH_EVENT_single_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 857), 0);
}

int Speech_triple_excited()
{
    RecordSpeechEvent(SPEECH_EVENT_triple_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 858), 0);
}

int Speech_hit_ball_passes_fielder(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_ball_passes_fielder);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 859), 3, parm1, parm2, parm3);
}

int Speech_ball_lands_foul(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_lands_foul);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 860), 1, parm1);
}

int Speech_first_pitch_of_game()
{
    RecordSpeechEvent(SPEECH_EVENT_first_pitch_of_game);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 861), 0);
}

int Speech_strikeout_3pitch_level_1(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_3pitch_level_1);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 862), 3, parm1, parm2, parm3);
}

int Speech_ball_lands_foul_barley(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_lands_foul_barley);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 867), 2, parm1, parm2);
}

int Speech_ball_short_of_wall()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_short_of_wall);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 868), 0);
}

int Speech_ball_hits_wall()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_hits_wall);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 869), 0);
}

int Speech_batter_intro_gleadoff(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_intro_gleadoff);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 871), 2, parm1, parm2);
}

int Speech_runscore_post_play(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_post_play);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 873), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_stolen_base_stat_rnnr(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_stat_rnnr);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 875), 3, parm1, parm2, parm3);
}

int Speech_walks_stat(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_walks_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 877), 2, parm1, parm2);
}

int Speech_winning_loosing_pitcher(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_winning_loosing_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 880), 3, parm1, parm2, parm3);
}

int Speech_saving_pitcher(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_saving_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 881), 2, parm1, parm2);
}

int Speech_game_win_series(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_game_win_series);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 882), 3, parm1, parm2, parm3);
}

int Speech_EA_promo()
{
    RecordSpeechEvent(SPEECH_EVENT_EA_promo);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 884), 0);
}

int Speech_catch_for_out_difficult_cc(int parm1, int parm2, int parm3, int parm4, int parm5,
                                      int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_difficult_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 887), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_error_throw_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_error_throw_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 888), 1, parm1);
}

int Speech_bean_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_bean_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 889), 3, parm1, parm2, parm3);
}

int Speech_bunt_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 890), 2, parm1, parm2);
}

int Speech_double_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_double_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 893), 4, parm1, parm2, parm3, parm4);
}

int Speech_double_rbi_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_double_rbi_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 894), 2, parm1, parm2);
}

int Speech_double_werror_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_double_werror_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 895), 0);
}

int Speech_run_moves_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_run_moves_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 896), 3, parm1, parm2, parm3);
}

int Speech_hit_scores_walk_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_scores_walk_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 897), 0);
}

int Speech_single_infield_clsply_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_single_infield_clsply_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 898), 1, parm1);
}

int Speech_single_infield_nothrow_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_single_infield_nothrow_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 899), 0);
}

int Speech_hr_inside_park_werror_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_inside_park_werror_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 900), 0);
}

int Speech_hit_and_run_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_and_run_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 901), 0);
}

int Speech_hit_and_run_no_hit_batter_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_and_run_no_hit_batter_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 902), 1, parm1);
}

int Speech_triple_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_triple_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 903), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_triple_werror_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_triple_werror_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 904), 0);
}

int Speech_hr_off_pole_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_off_pole_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 905), 0);
}

int Speech_ball_short_of_wall_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_short_of_wall_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 906), 1, parm1);
}

int Speech_catch_for_out_nomove_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_nomove_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 907), 2, parm1, parm2);
}

int Speech_doubleplay_cc(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_doubleplay_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 909), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_stolen_base_unsuccessful_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_unsuccessful_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 910), 1, parm1);
}

int Speech_infield_fly_out_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_infield_fly_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 911), 0);
}

int Speech_rundown_out_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_rundown_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 912), 0);
}

int Speech_field_groundball_for_out_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_field_groundball_for_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 914), 4, parm1, parm2, parm3, parm4);
}

int Speech_strikeout_level_1_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5,
                                     int parm6, int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_level_1_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 915), 7, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7);
}

int Speech_throw_outfldr_to_cutoff()
{
    RecordSpeechEvent(SPEECH_EVENT_throw_outfldr_to_cutoff);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 916), 0);
}

int Speech_stolen_base(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 917), 2, parm1, parm2);
}

int Speech_stolen_base_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 919), 3, parm1, parm2, parm3);
}

int Speech_stolen_base_bigleadoff_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_bigleadoff_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 920), 0);
}

int Speech_throw_for_out_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                            int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_throw_for_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 921), 7, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7);
}

int Speech_throw_beats_steal_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_throw_beats_steal_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 923), 2, parm1, parm2);
}

int Speech_throw_bad_for_out_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_throw_bad_for_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 924), 1, parm1);
}

int Speech_throw_cutoff_for_out_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_throw_cutoff_for_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 925), 0);
}

int Speech_strikeout_3pitch_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_3pitch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 926), 1, parm1);
}

int Speech_strikeout_cc_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                int parm7, int parm8, int parm9, int parm10)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_cc_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 928), 10, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10);
}

int Speech_strikeout_from_behind_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_from_behind_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 931), 0);
}

int Speech_strikeout_from_ahead_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_from_ahead_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 932), 0);
}

int Speech_strikeout_foul_bunt_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_foul_bunt_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 933), 2, parm1, parm2);
}

int Speech_walk_1stpitch_strike_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_1stpitch_strike_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 939), 1, parm1);
}

int Speech_walk_1stpitch_ball_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_1stpitch_ball_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 940), 1, parm1);
}

int Speech_walks_pitcher_multi_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_walks_pitcher_multi_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 941), 2, parm1, parm2);
}

int Speech_strike_missed_bunt(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_missed_bunt);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 942), 1, parm1);
}

int Speech_stolen_base_wno_throw()
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_wno_throw);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 945), 0);
}

int Speech_sacfly_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 947), 2, parm1, parm2);
}

int Speech_sacfly_not_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly_not_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 948), 2, parm1, parm2);
}

int Speech_broken_bat_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_broken_bat_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 950), 1, parm1);
}

int Speech_stolen_base_dblstl()
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_dblstl);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 953), 0);
}

int Speech_sacfly(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 955), 1, parm1);
}

int Speech_sacfly_runscore()
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly_runscore);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 956), 0);
}

int Speech_fldrMovesToCtchHitBllDiff(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_fldrMovesToCtchHitBllDiff);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 957), 2, parm1, parm2);
}

int Speech_no_hitter_possible(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_no_hitter_possible);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 959), 3, parm1, parm2, parm3);
}

int Speech_fielder_positioning(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_fielder_positioning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 961), 3, parm1, parm2, parm3);
}

int Speech_penultimate_inning(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_penultimate_inning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 966), 4, parm1, parm2, parm3, parm4);
}

int Speech_fielder_ready_to_catch_hit_ball(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_fielder_ready_to_catch_hit_ball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 967), 2, parm1, parm2);
}

int Speech_blowout(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_blowout);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 968), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_hit_by_pitch_stat(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_by_pitch_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 969), 4, parm1, parm2, parm3, parm4);
}

int Speech_pitcher_reaches_7th_inning(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_reaches_7th_inning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 971), 2, parm1, parm2);
}

int Speech_rbi_stat(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_rbi_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 972), 3, parm1, parm2, parm3);
}

int Speech_perfect_game_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_perfect_game_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 973), 1, parm1);
}

int Speech_closer_pitches_2nd_inning_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_closer_pitches_2nd_inning_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 974), 0);
}

int Speech_collision_runner_out_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_collision_runner_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 975), 1, parm1);
}

int Speech_batter_intro_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                           int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_intro_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 976), 8, parm1, parm2, parm3, parm4, parm5, parm6,
                        parm7, parm8);
}

int Speech_hr_off_pole()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_off_pole);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 977), 0);
}

int Speech_sacfly_not_wout_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly_not_wout_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 986), 1, parm1);
}

int Speech_starting_pitcher_intro(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_starting_pitcher_intro);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 993), 4, parm1, parm2, parm3, parm4);
}

int Speech_doubleplay_pre_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_doubleplay_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 994), 1, parm1);
}

int Speech_bunt_pre_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 995), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_hit_behind_runner_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_behind_runner_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 996), 3, parm1, parm2, parm3);
}

int Speech_hit_and_run_pre_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_and_run_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 997), 2, parm1, parm2);
}

int Speech_hit_and_run_not_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_and_run_not_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 998), 0);
}

int Speech_send_runner_cc(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_send_runner_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 999), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_steal_pre_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_steal_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1000), 3, parm1, parm2, parm3);
}

int Speech_sacfly_pre_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_sacfly_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1001), 2, parm1, parm2);
}

int Speech_scoring_opportunity_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_scoring_opportunity_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1003), 1, parm1);
}

int Speech_walk_after_many_pitches_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_after_many_pitches_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1013), 2, parm1, parm2);
}

int Speech_bunt_pre_pitcher_at_bat_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_pre_pitcher_at_bat_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1015), 2, parm1, parm2);
}

int Speech_catch_bouncing_ball(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_bouncing_ball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1017), 1, parm1);
}

int Speech_catch_for_out_not()
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_not);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1018), 0);
}

int Speech_field_groundball(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_field_groundball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1021), 2, parm1, parm2);
}

int Speech_bunt_pstply(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_pstply);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1022), 1, parm1);
}

int Speech_hit_not_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_not_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1032), 2, parm1, parm2);
}

int Speech_replay()
{
    RecordSpeechEvent(SPEECH_EVENT_replay);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1034), 0);
}

int Speech_round_base(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_round_base);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1035), 1, parm1);
}

int Speech_penultimate_inning_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_penultimate_inning_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1038), 4, parm1, parm2, parm3, parm4);
}

int Speech_score_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_score_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1039), 2, parm1, parm2);
}

int Speech_score_team_catches_up_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_score_team_catches_up_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1040), 2, parm1, parm2);
}

int Speech_single_stat(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_single_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1041), 3, parm1, parm2, parm3);
}

int Speech_hit_not_off_bad_pitch_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_not_off_bad_pitch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1045), 0);
}

int Speech_hit_off_bad_pitch_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_off_bad_pitch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1046), 0);
}

int Speech_hr_obvious_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_obvious_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1047), 0);
}

int Speech_strikeout_foul_tip()
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_foul_tip);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1048), 0);
}

int Speech_runner_takes_extra_base_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_runner_takes_extra_base_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1051), 0);
}

int Speech_runner_takes_extra_base_not_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_runner_takes_extra_base_not_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1052), 0);
}

int Speech_ball_drifts_foul(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_drifts_foul);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1053), 2, parm1, parm2);
}

int Speech_ball_just_hr_of_pole()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_just_hr_of_pole);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1054), 0);
}

int Speech_hit_outcome_prediction(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                  int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_outcome_prediction);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1055), 7, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7);
}

int Speech_runner_retreats(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_runner_retreats);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1056), 1, parm1);
}

int Speech_score_team_increases_lead_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_score_team_increases_lead_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1057), 1, parm1);
}

int Speech_bean_almost_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_bean_almost_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1058), 1, parm1);
}

int Speech_player_fails_fundamentals_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_player_fails_fundamentals_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1059), 0);
}

int Speech_hit_ball_gets_through_infield(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_ball_gets_through_infield);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1060), 4, parm1, parm2, parm3, parm4);
}

int Speech_starting_pitcher_intro_awytm(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_starting_pitcher_intro_awytm);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1071), 3, parm1, parm2, parm3);
}

int Speech_batter_intro(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_intro);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1103), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_on_deck_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_on_deck_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1124), 1, parm1);
}

int Speech_ball_bounces_off_player(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_bounces_off_player);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1126), 1, parm1);
}

int Speech_ejection(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_ejection);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1128), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_foul_tip(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_tip);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1129), 2, parm1, parm2);
}

int Speech_rundown()
{
    RecordSpeechEvent(SPEECH_EVENT_rundown);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1131), 0);
}

int Speech_runner_stops()
{
    RecordSpeechEvent(SPEECH_EVENT_runner_stops);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1132), 0);
}

int Speech_strike_failed_checkswing(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_failed_checkswing);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1133), 1, parm1);
}

int Speech_milestone(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_milestone);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1135), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_reach_via_wildpitch()
{
    RecordSpeechEvent(SPEECH_EVENT_reach_via_wildpitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1138), 0);
}

int Speech_runner_advances_from_1b_to_3b()
{
    RecordSpeechEvent(SPEECH_EVENT_runner_advances_from_1b_to_3b);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1139), 0);
}

int Speech_runner_advances_from_2b_to_hp()
{
    RecordSpeechEvent(SPEECH_EVENT_runner_advances_from_2b_to_hp);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1140), 0);
}

int Speech_catch_barehanded(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_barehanded);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1141), 1, parm1);
}

int Speech_ball_cc_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                           int parm7, int parm8, int parm9, int parm10, int parm11, int parm12)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_cc_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1144), 12, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12);
}

int Speech_strike_cc_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                             int parm7, int parm8, int parm9, int parm10, int parm11, int parm12,
                             int parm13, int parm14)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_cc_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1148), 14, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12, parm13, parm14);
}

int Speech_bunt_withdrawn()
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_withdrawn);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1150), 0);
}

int Speech_no_hitter(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_no_hitter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1152), 1, parm1);
}

int Speech_long_at_bat()
{
    RecordSpeechEvent(SPEECH_EVENT_long_at_bat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1162), 0);
}

int Speech_batted_ball_hits_runner()
{
    RecordSpeechEvent(SPEECH_EVENT_batted_ball_hits_runner);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1163), 0);
}

int Speech_hit_by_pitch_injury_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hit_by_pitch_injury_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1164), 0);
}

int Speech_bobble()
{
    RecordSpeechEvent(SPEECH_EVENT_bobble);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1165), 0);
}

int Speech_bunt_rnnr_out(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_rnnr_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1169), 1, parm1);
}

int Speech_bunt_unsuccessful_rnr_no_advnc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_unsuccessful_rnr_no_advnc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1170), 2, parm1, parm2);
}

int Speech_underperforming_batter()
{
    RecordSpeechEvent(SPEECH_EVENT_underperforming_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1172), 0);
}

int Speech_ump_swing_check(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ump_swing_check);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1173), 1, parm1);
}

int Speech_collision(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_collision);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1174), 2, parm1, parm2);
}

int Speech_collision_ball_in(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_collision_ball_in);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1175), 1, parm1);
}

int Speech_collision_ball_out(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_collision_ball_out);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1176), 1, parm1);
}

int Speech_infield_fly()
{
    RecordSpeechEvent(SPEECH_EVENT_infield_fly);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1179), 0);
}

int Speech_pitcher_warmup(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_warmup);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1180), 3, parm1, parm2, parm3);
}

int Speech_strike_obvious_ball(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_obvious_ball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1182), 3, parm1, parm2, parm3);
}

int Speech_slide_to_kill_doubleplay()
{
    RecordSpeechEvent(SPEECH_EVENT_slide_to_kill_doubleplay);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1183), 0);
}

int Speech_ptcom_stuff_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_ptcom_stuff_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1185), 0);
}

int Speech_ptcom_no_stuff_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_ptcom_no_stuff_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1186), 0);
}

int Speech_cycle_pre_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_cycle_pre_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1190), 1, parm1);
}

int Speech_ball_dropped_runner_safe()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_dropped_runner_safe);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1193), 0);
}

int Speech_mound_visit_effectiveness(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_mound_visit_effectiveness);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1195), 1, parm1);
}

int Speech_hit_outcome_prediction_excited(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_outcome_prediction_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1222), 3, parm1, parm2, parm3);
}

int Speech_slide_to_kill_dp_unsuccessful(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_slide_to_kill_dp_unsuccessful);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1223), 1, parm1);
}

int Speech_slide_to_kill_dp_no_throw()
{
    RecordSpeechEvent(SPEECH_EVENT_slide_to_kill_dp_no_throw);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1224), 0);
}

int Speech_slide_to_kill_dp_bad_throw()
{
    RecordSpeechEvent(SPEECH_EVENT_slide_to_kill_dp_bad_throw);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1225), 0);
}

int Speech_hitless_inning(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hitless_inning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1229), 2, parm1, parm2);
}

int Speech_wins_in_row_post(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_wins_in_row_post);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1230), 2, parm1, parm2);
}

int Speech_wins_in_row_pre(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_wins_in_row_pre);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1231), 2, parm1, parm2);
}

int Speech_runscore_ibb()
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_ibb);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1234), 0);
}

int Speech_catch_for_out_at_wall(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_at_wall);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1235), 2, parm1, parm2);
}

int Speech_charge_mound()
{
    RecordSpeechEvent(SPEECH_EVENT_charge_mound);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1240), 0);
}

int Speech_safe_call_more_than_one_runner(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_safe_call_more_than_one_runner);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1241), 1, parm1);
}

int Speech_hit_broken_bat(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_broken_bat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1243), 3, parm1, parm2, parm3);
}

int Speech_substitution_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1247), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_substitution_multiplayer()
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_multiplayer);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1252), 0);
}

int Speech_foul_off_foot(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_off_foot);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1255), 1, parm1);
}

int Speech_catcher_blocks_pitch(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_catcher_blocks_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1256), 1, parm1);
}

int Speech_ball_just_foul_of_pole()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_just_foul_of_pole);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1259), 0);
}

int Speech_ball_lands_fair_barley()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_lands_fair_barley);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1261), 0);
}

int Speech_pickoff_attempt_catcher_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_pickoff_attempt_catcher_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1272), 0);
}

int Speech_passed_ball_strike_3(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_passed_ball_strike_3);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1298), 1, parm1);
}

int Speech_phase1_pitcher_comment(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_phase1_pitcher_comment);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1332), 2, parm1, parm2);
}

int Speech_cyYoungAward(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_cyYoungAward);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1342), 1, parm1);
}

int Speech_pitcherArmAngle(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherArmAngle);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1344), 1, parm1);
}

int Speech_pitcherStamina(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherStamina);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1346), 1, parm1);
}

int Speech_pitcherSize(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherSize);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1347), 1, parm1);
}

int Speech_rolaidsReliefAward(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_rolaidsReliefAward);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1348), 1, parm1);
}

int Speech_pitchersYearsInLeague(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitchersYearsInLeague);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1350), 1, parm1);
}

int Speech_pitcherNumberofGoodPitches(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherNumberofGoodPitches);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1351), 2, parm1, parm2);
}

int Speech_pitcherWinsandLosses(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherWinsandLosses);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1353), 2, parm1, parm2);
}

int Speech_pitcherNumberofPitches(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherNumberofPitches);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1357), 1, parm1);
}

int Speech_pitcherRatedPitch(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherRatedPitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1360), 2, parm1, parm2);
}

int Speech_pitcherBestPitch(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherBestPitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1362), 3, parm1, parm2, parm3);
}

int Speech_pitcherPitchList(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherPitchList);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1364), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_pitcherInningsandAverages(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherInningsandAverages);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1365), 3, parm1, parm2, parm3);
}

int Speech_pitcherKper9Innings(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherKper9Innings);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1366), 1, parm1);
}

int Speech_pitcherBBper9innings(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherBBper9innings);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1367), 1, parm1);
}

int Speech_pitcherKinSeason(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherKinSeason);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1369), 1, parm1);
}

int Speech_strikeout_level_1_batter(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_level_1_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1370), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_strike_cc_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                            int parm7, int parm8, int parm9, int parm10, int parm11, int parm12,
                            int parm13)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_cc_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1371), 13, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12, parm13);
}

int Speech_strike_level_1_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                 int parm7, int parm8, int parm9, int parm10)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_level_1_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1372), 10, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10);
}

int Speech_ball_cc_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                          int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_cc_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1374), 7, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7);
}

int Speech_ball_level_1_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                               int parm7, int parm8, int parm9)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_level_1_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1375), 9, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9);
}

int Speech_batter_accolade(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_accolade);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1376), 2, parm1, parm2);
}

int Speech_batter_footspeed(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_footspeed);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1377), 1, parm1);
}

int Speech_bunting_ability(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_bunting_ability);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1378), 1, parm1);
}

int Speech_contact_hitter(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_contact_hitter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1379), 2, parm1, parm2);
}

int Speech_pitcher_batting(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_batting);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1380), 1, parm1);
}

int Speech_success_vrs_left_handers(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_success_vrs_left_handers);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1383), 2, parm1, parm2);
}

int Speech_success_vrs_right_handers(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_success_vrs_right_handers);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1384), 2, parm1, parm2);
}

int Speech_switch_hitters_best_side(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_switch_hitters_best_side);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1387), 2, parm1, parm2);
}

int Speech_batterCurrentSeasonStat(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_batterCurrentSeasonStat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1388), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_batterPreviousSeasonStat(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_batterPreviousSeasonStat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1389), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_batter_current_avg_hr_rbi(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_avg_hr_rbi);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1392), 4, parm1, parm2, parm3, parm4);
}

int Speech_batter_current_2b(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_2b);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1395), 2, parm1, parm2);
}

int Speech_batter_current_3b(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_3b);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1397), 2, parm1, parm2);
}

int Speech_batter_current_hits(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_hits);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1402), 2, parm1, parm2);
}

int Speech_batter_current_runs_scored(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_runs_scored);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1404), 2, parm1, parm2);
}

int Speech_batter_current_stolen_bases(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_current_stolen_bases);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1406), 2, parm1, parm2);
}

int Speech_batter_intro_w_hits_atbats(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_intro_w_hits_atbats);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1410), 4, parm1, parm2, parm3, parm4);
}

int Speech_batter_intro_w_solo_stat(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_intro_w_solo_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1411), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_firmament_opacity_comment(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_firmament_opacity_comment);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1414), 1, parm1);
}

int Speech_temperature_comment(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_temperature_comment);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1415), 1, parm1);
}

int Speech_mow_pattern_comment(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_mow_pattern_comment);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1416), 1, parm1);
}

int Speech_ball_w_checked_swing(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_w_checked_swing);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1417), 1, parm1);
}

int Speech_wild_pitch_ball_to_backstop()
{
    RecordSpeechEvent(SPEECH_EVENT_wild_pitch_ball_to_backstop);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1419), 0);
}

int Speech_rnnr_advncs_via_wild_pitch()
{
    RecordSpeechEvent(SPEECH_EVENT_rnnr_advncs_via_wild_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1421), 0);
}

int Speech_runscore_via_wild_pitch()
{
    RecordSpeechEvent(SPEECH_EVENT_runscore_via_wild_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1422), 0);
}

int Speech_rnnrs_advnc_via_wild_pitch(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_rnnrs_advnc_via_wild_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1423), 1, parm1);
}

int Speech_rnnrs_advnc_scr_via_wild_pitch()
{
    RecordSpeechEvent(SPEECH_EVENT_rnnrs_advnc_scr_via_wild_pitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1424), 0);
}

int Speech_throw_1b_to_pitcher()
{
    RecordSpeechEvent(SPEECH_EVENT_throw_1b_to_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1425), 0);
}

int Speech_ball_tipped_off_glove()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_tipped_off_glove);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1431), 0);
}

int Speech_outfielder_arm_power(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_outfielder_arm_power);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1432), 2, parm1, parm2);
}

int Speech_foul_off_catcher(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_off_catcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1435), 1, parm1);
}

int Speech_too_many_mistake_pitches_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_too_many_mistake_pitches_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1437), 0);
}

int Speech_too_many_balls_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_too_many_balls_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1438), 0);
}

int Speech_too_many_walks_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_too_many_walks_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1439), 0);
}

int Speech_pitcher_vrs_pitcher_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_vrs_pitcher_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1440), 0);
}

int Speech_pitcher_vrs_8th_hitter()
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_vrs_8th_hitter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1441), 0);
}

int Speech_mound_visit(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_mound_visit);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1443), 1, parm1);
}

int Speech_first_pitch_of_game_strike()
{
    RecordSpeechEvent(SPEECH_EVENT_first_pitch_of_game_strike);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1444), 0);
}

int Speech_first_pitch_of_game_ball()
{
    RecordSpeechEvent(SPEECH_EVENT_first_pitch_of_game_ball);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1445), 0);
}

int Speech_safe_called_out_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_safe_called_out_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1447), 0);
}

int Speech_out_called_safe_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_out_called_safe_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1448), 0);
}

int Speech_foul_multi_w2strikes_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_multi_w2strikes_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1454), 2, parm1, parm2);
}

int Speech_strike_misexecuted_swing_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_strike_misexecuted_swing_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1455), 0);
}

int Speech_single_via_checkswing_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_single_via_checkswing_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1456), 0);
}

int Speech_single_via_checkswing_w_rnnr_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_single_via_checkswing_w_rnnr_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1457), 0);
}

int Speech_ball_wcheckswing_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_wcheckswing_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1459), 0);
}

int Speech_strike_wcheckswing_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_strike_wcheckswing_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1460), 0);
}

int Speech_batting_order(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_batting_order);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1461), 1, parm1);
}

int Speech_first_run_of_game()
{
    RecordSpeechEvent(SPEECH_EVENT_first_run_of_game);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1462), 0);
}

int Speech_hr_off_1st_pitch_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_hr_off_1st_pitch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1463), 0);
}

int Speech_2_out_hit(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_2_out_hit);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1466), 2, parm1, parm2);
}

int Speech_on_deck(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_on_deck);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1470), 4, parm1, parm2, parm3, parm4);
}

int Speech_hit_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1472), 3, parm1, parm2, parm3);
}

int Speech_foul_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1473), 3, parm1, parm2, parm3);
}

int Speech_warning()
{
    RecordSpeechEvent(SPEECH_EVENT_warning);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1477), 0);
}

int Speech_walks_stat_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_walks_stat_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1478), 2, parm1, parm2);
}

int Speech_hr_in_game_stat_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hr_in_game_stat_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1484), 3, parm1, parm2, parm3);
}

int Speech_doubleplay_stat(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_doubleplay_stat);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1486), 2, parm1, parm2);
}

int Speech_no_hitter_possible_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_no_hitter_possible_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1490), 0);
}

int Speech_ball_tipped_off_glove_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_ball_tipped_off_glove_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1593), 0);
}

int Speech_bobble_for_error()
{
    RecordSpeechEvent(SPEECH_EVENT_bobble_for_error);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1594), 0);
}

int Speech_foul_catchable(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_catchable);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1596), 2, parm1, parm2);
}

int Speech_ball_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                   int parm8, int parm9, int parm10, int parm11, int parm12)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1597), 12, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12);
}

int Speech_strike_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                     int parm8, int parm9, int parm10, int parm11, int parm12, int parm13,
                     int parm14)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1598), 14, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11, parm12, parm13, parm14);
}

int Speech_strikeout_cc(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1600), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_many_balls_cc_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                                 int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_many_balls_cc_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1601), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_many_balls_cc_catcher(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_many_balls_cc_catcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1602), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_mnyPtchsOfSameTypePstBall(int parm1, int parm2, int parm3, int parm4, int parm5,
                                     int parm6, int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_mnyPtchsOfSameTypePstBall);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1604), 7, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7);
}

int Speech_mnyPtchsOfSameTypePstStrk(int parm1, int parm2, int parm3, int parm4, int parm5,
                                     int parm6, int parm7, int parm8, int parm9, int parm10,
                                     int parm11)
{
    RecordSpeechEvent(SPEECH_EVENT_mnyPtchsOfSameTypePstStrk);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1605), 11, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9, parm10, parm11);
}

int Speech_mnyPtchsOfSameType(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_mnyPtchsOfSameType);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1606), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_ball_level_1(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_level_1);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1607), 7, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7);
}

int Speech_strike_level_1(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                          int parm7)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_level_1);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1608), 7, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7);
}

int Speech_strikeout_level_1(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeout_level_1);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1609), 4, parm1, parm2, parm3, parm4);
}

int Speech_catch_for_out_foul(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_foul);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1614), 2, parm1, parm2);
}

int Speech_catch_for_out_foul_difficult(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_foul_difficult);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1615), 1, parm1);
}

int Speech_catch_for_out_cc_Fielder(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_cc_Fielder);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1620), 3, parm1, parm2, parm3);
}

int Speech_catch_for_out_cc_Batter(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_catch_for_out_cc_Batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1621), 3, parm1, parm2, parm3);
}

int Speech_sliding_catch()
{
    RecordSpeechEvent(SPEECH_EVENT_sliding_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1623), 0);
}

int Speech_running_catch(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_running_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1625), 3, parm1, parm2, parm3);
}

int Speech_over_shoulder_catch(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_over_shoulder_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1626), 2, parm1, parm2);
}

int Speech_jumping_catch()
{
    RecordSpeechEvent(SPEECH_EVENT_jumping_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1627), 0);
}

int Speech_homerun_robbing_catch()
{
    RecordSpeechEvent(SPEECH_EVENT_homerun_robbing_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1628), 0);
}

int Speech_foot_off_bag_catch()
{
    RecordSpeechEvent(SPEECH_EVENT_foot_off_bag_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1630), 0);
}

int Speech_diving_catch()
{
    RecordSpeechEvent(SPEECH_EVENT_diving_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1631), 0);
}

int Speech_wall_climbing_catch_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_wall_climbing_catch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1632), 1, parm1);
}

int Speech_running_catch_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_running_catch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1634), 2, parm1, parm2);
}

int Speech_diving_catch_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_diving_catch_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1635), 2, parm1, parm2);
}

int Speech_backhanded_catch(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_backhanded_catch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1638), 2, parm1, parm2);
}

int Speech_diving_catch_not(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_diving_catch_not);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1640), 2, parm1, parm2);
}

int Speech_diving_catch_not_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_diving_catch_not_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1641), 0);
}

int Speech_double_steal_with_single_putout(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_double_steal_with_single_putout);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1642), 1, parm1);
}

int Speech_team_in_last_place_cc()
{
    RecordSpeechEvent(SPEECH_EVENT_team_in_last_place_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1643), 0);
}

int Speech_strikeouts_in_game_batter_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeouts_in_game_batter_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1644), 1, parm1);
}

int Speech_bunt_for_hit_bunter_putout_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_for_hit_bunter_putout_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1645), 2, parm1, parm2);
}

int Speech_bunt_with_putout(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bunt_with_putout);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1647), 2, parm1, parm2);
}

int Speech_bunting_strikeout_cc(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_bunting_strikeout_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1648), 3, parm1, parm2, parm3);
}

int Speech_unsuccessful_squeezeplay()
{
    RecordSpeechEvent(SPEECH_EVENT_unsuccessful_squeezeplay);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1649), 0);
}

int Speech_buntUnsuccessfulRnrNoAdvnc_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_buntUnsuccessfulRnrNoAdvnc_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1650), 1, parm1);
}

int Speech_substitution_batter(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1651), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_substitution_fielder(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_fielder);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1652), 4, parm1, parm2, parm3, parm4);
}

int Speech_substitution_runner(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_runner);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1653), 4, parm1, parm2, parm3, parm4);
}

int Speech_incoming_player_comment_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_incoming_player_comment_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1654), 4, parm1, parm2, parm3, parm4);
}

int Speech_outgoing_player_comment_cc(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_outgoing_player_comment_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1655), 4, parm1, parm2, parm3, parm4);
}

int Speech_substitution_doubleswitch(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_substitution_doubleswitch);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1656), 2, parm1, parm2);
}

int Speech_substitutionHndnsMtchup(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_substitutionHndnsMtchup);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1657), 4, parm1, parm2, parm3, parm4);
}

int Speech_substitutionHndnsMtchup_cc(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_substitutionHndnsMtchup_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1658), 2, parm1, parm2);
}

int Speech_strikeouts_in_season_pitcher_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strikeouts_in_season_pitcher_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1661), 1, parm1);
}

int Speech_batter_hits_and_at_bats(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_hits_and_at_bats);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1663), 2, parm1, parm2);
}

int Speech_batter_hits_in_game(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_hits_in_game);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1665), 2, parm1, parm2);
}

int Speech_batter_footspeed_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_footspeed_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1672), 1, parm1);
}

int Speech_game_ending_homerun(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_game_ending_homerun);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1674), 2, parm1, parm2);
}

int Speech_fldrMovesToCtchHitBllEasy(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_fldrMovesToCtchHitBllEasy);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1679), 3, parm1, parm2, parm3);
}

int Speech_grandslam()
{
    RecordSpeechEvent(SPEECH_EVENT_grandslam);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1683), 0);
}

int Speech_grandslam_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_grandslam_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1684), 1, parm1);
}

int Speech_stolen_base_stat_ptchr(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_stolen_base_stat_ptchr);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1685), 1, parm1);
}

int Speech_strike_fouled_bunt_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_fouled_bunt_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1690), 1, parm1);
}

int Speech_Walk_Pitch_was_Corner_strike()
{
    RecordSpeechEvent(SPEECH_EVENT_Walk_Pitch_was_Corner_strike);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1696), 0);
}

int Speech_Walk_Pitch_was_High_low_strike()
{
    RecordSpeechEvent(SPEECH_EVENT_Walk_Pitch_was_High_low_strike);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1697), 0);
}

int Speech_starting_lineup_home_team()
{
    RecordSpeechEvent(SPEECH_EVENT_starting_lineup_home_team);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1698), 0);
}

int Speech_starting_lineup_away_team()
{
    RecordSpeechEvent(SPEECH_EVENT_starting_lineup_away_team);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1699), 0);
}

int Speech_defensive_alignment()
{
    RecordSpeechEvent(SPEECH_EVENT_defensive_alignment);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1700), 0);
}

int Speech_ball_LTT(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                    int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1701), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_strike_LTT(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
                      int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1702), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_ball_LTT_Pitcher(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                            int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_LTT_Pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1703), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_ball_LTT_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_LTT_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1705), 6, parm1, parm2, parm3, parm4, parm5,
                        parm6);
}

int Speech_strike_LTT_pitcher(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_LTT_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1706), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_strike_LTT_batter(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_strike_LTT_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1707), 4, parm1, parm2, parm3, parm4);
}

int Speech_pitch_intro_LTT(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_pitch_intro_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1709), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_foul_obvious_LTT(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                            int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_foul_obvious_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1714), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_ball_lands_foul_LTT(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_ball_lands_foul_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1715), 4, parm1, parm2, parm3, parm4);
}

int Speech_double_cc_fielder(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_double_cc_fielder);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1716), 2, parm1, parm2);
}

int Speech_double_cc_batter(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_double_cc_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1717), 4, parm1, parm2, parm3, parm4);
}

int Speech_hit_uncatchable_LTT(int parm1, int parm2, int parm3)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_uncatchable_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1718), 3, parm1, parm2, parm3);
}

int Speech_strkeout_cc_batter(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                              int parm7, int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_strkeout_cc_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1719), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_count_postpitch_LTT(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_count_postpitch_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1724), 1, parm1);
}

int Speech_count(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_count);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1726), 1, parm1);
}

int Speech_hits_and_runs(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_hits_and_runs);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1727), 2, parm1, parm2);
}

int Speech_bases_and_outs(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_bases_and_outs);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1728), 2, parm1, parm2);
}

int Speech_team_leads_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_team_leads_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1729), 1, parm1);
}

int Speech_team_trails_cc(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_team_trails_cc);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1730), 1, parm1);
}

int Speech_double_cc_pitcher(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_double_cc_pitcher);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1731), 2, parm1, parm2);
}

int Speech_hit(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6, int parm7,
               int parm8)
{
    RecordSpeechEvent(SPEECH_EVENT_hit);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1732), 8, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8);
}

int Speech_hit_excited(int parm1, int parm2, int parm3, int parm4, int parm5)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_excited);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1733), 5, parm1, parm2, parm3, parm4, parm5);
}

int Speech_hit_LTT(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_hit_LTT);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1734), 4, parm1, parm2, parm3, parm4);
}

int Speech_ARMngArgsDscsnEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsDscsnEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1736), 0);
}

int Speech_ARMngArgsDsgrmNEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsDsgrmNEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1737), 0);
}

int Speech_ARMngArgsFghtNEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsFghtNEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1738), 0);
}

int Speech_ARMngArgsDsgrmEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsDsgrmEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1739), 0);
}

int Speech_ARMngArgsFghtEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsFghtEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1740), 0);
}

int Speech_ARMngApprchUmp()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngApprchUmp);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1741), 0);
}

int Speech_ARDgtRctMdBstEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARDgtRctMdBstEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1742), 0);
}

int Speech_ARDgtRctMdBstNEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARDgtRctMdBstNEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1743), 0);
}

int Speech_ARDgtRctMdPnltyNEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARDgtRctMdPnltyNEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1744), 0);
}

int Speech_ARDgtRctMdPnltyEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARDgtRctMdPnltyEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1745), 0);
}

int Speech_ARMngArgsDscsnNEjct()
{
    RecordSpeechEvent(SPEECH_EVENT_ARMngArgsDscsnNEjct);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1746), 0);
}

int Speech_walk_leadoff_batter(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_walk_leadoff_batter);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1747), 2, parm1, parm2);
}

int Speech_injury()
{
    RecordSpeechEvent(SPEECH_EVENT_injury);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1750), 0);
}

int Speech_score_team_trails(int parm1, int parm2, int parm3, int parm4, int parm5, int parm6,
                             int parm7, int parm8, int parm9)
{
    RecordSpeechEvent(SPEECH_EVENT_score_team_trails);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1753), 9, parm1, parm2, parm3, parm4, parm5,
                        parm6, parm7, parm8, parm9);
}

int Speech_penultimate_worldSeriesWin()
{
    RecordSpeechEvent(SPEECH_EVENT_penultimate_worldSeriesWin);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1806), 0);
}

int Speech_pitcher_catches_comebacker(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcher_catches_comebacker);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1808), 1, parm1);
}

int Speech_batter_previous_avg_hr_rbi(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_batter_previous_avg_hr_rbi);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1834), 4, parm1, parm2, parm3, parm4);
}

int Speech_triple_slowrunner()
{
    RecordSpeechEvent(SPEECH_EVENT_triple_slowrunner);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1835), 0);
}

int Speech_pitcherERA(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_pitcherERA);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1836), 1, parm1);
}

int Speech_wrigley_groundrule_double()
{
    RecordSpeechEvent(SPEECH_EVENT_wrigley_groundrule_double);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1838), 0);
}

int Speech_world_series_ending_homerun()
{
    RecordSpeechEvent(SPEECH_EVENT_world_series_ending_homerun);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1840), 0);
}

int Speech_announcer_intro_allstar_game(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_announcer_intro_allstar_game);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1842), 1, parm1);
}

int Speech_announcer_intro_playoff(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_announcer_intro_playoff);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1843), 2, parm1, parm2);
}

int Speech_team_matchup_playoff(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_team_matchup_playoff);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1844), 4, parm1, parm2, parm3, parm4);
}

int Speech_announcer_intro(int parm1, int parm2)
{
    RecordSpeechEvent(SPEECH_EVENT_announcer_intro);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1845), 2, parm1, parm2);
}

int Speech_team_matchup(int parm1, int parm2, int parm3, int parm4)
{
    RecordSpeechEvent(SPEECH_EVENT_team_matchup);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1846), 4, parm1, parm2, parm3, parm4);
}

int Speech_stadium_fly_in(int parm1)
{
    RecordSpeechEvent(SPEECH_EVENT_stadium_fly_in);
    return gSPCH_AddEvent(iSPCH_PackEventSpec(0, 0, 1847), 1, parm1);
}

// Databases 1 to 7. Their events have no number in the table and are not recorded; the names
// here carry the event id.

int Speech_UnkC000(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(6, 0, 0xC000), 2, parm1, parm2);
}

int Speech_Unk6075(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6075), 2, parm1, parm2);
}

int Speech_Unk6077(int parm1, int parm2, int parm3)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6077), 3, parm1, parm2, parm3);
}

int Speech_Unk6079(int parm1, int parm2, int parm3)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6079), 3, parm1, parm2, parm3);
}

int Speech_Unk607B(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x607B), 1, parm1);
}

int Speech_Unk607D(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x607D), 1, parm1);
}

int Speech_Unk607E(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x607E), 1, parm1);
}

int Speech_Unk607F(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x607F), 1, parm1);
}

int Speech_Unk6083(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6083), 1, parm1);
}

int Speech_Unk6085(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6085), 1, parm1);
}

int Speech_Unk6087(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(3, 0, 0x6087), 1, parm1);
}

int Speech_Unk8089()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(4, 0, 0x8089), 0);
}

int Speech_Unk808A()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(4, 0, 0x808A), 0);
}

int Speech_Unk808F()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(4, 0, 0x808F), 0);
}

int Speech_Unk2008(int parm1, int parm2, int parm3, int parm4)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2008), 4, parm1, parm2, parm3, parm4);
}

int Speech_Unk2009(int parm1, int parm2, int parm3, int parm4)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2009), 4, parm1, parm2, parm3, parm4);
}

int Speech_Unk200C(int parm1, int parm2, int parm3, int parm4)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x200C), 4, parm1, parm2, parm3, parm4);
}

int Speech_Unk200D(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x200D), 1, parm1);
}

int Speech_Unk200E(int parm1, int parm2, int parm3, int parm4)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x200E), 4, parm1, parm2, parm3, parm4);
}

int Speech_Unk200F(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x200F), 2, parm1, parm2);
}

int Speech_Unk2011(int parm1, int parm2, int parm3)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2011), 3, parm1, parm2, parm3);
}

int Speech_Unk2012(int parm1, int parm2, int parm3)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2012), 3, parm1, parm2, parm3);
}

int Speech_Unk2013(int parm1, int parm2, int parm3)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2013), 3, parm1, parm2, parm3);
}

int Speech_Unk2014()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2014), 0);
}

int Speech_Unk2015()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2015), 0);
}

int Speech_Unk2016()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2016), 0);
}

int Speech_Unk2017()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2017), 0);
}

int Speech_Unk2018()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2018), 0);
}

int Speech_Unk2019()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x2019), 0);
}

int Speech_Unk201A()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x201A), 0);
}

int Speech_Unk201B()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x201B), 0);
}

int Speech_Unk201C()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x201C), 0);
}

int Speech_Unk201D()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x201D), 0);
}

int Speech_Unk201F()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(1, 0, 0x201F), 0);
}

int Speech_UnkE000()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(7, 0, 0xE000), 0);
}

int Speech_UnkE001()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(7, 0, 0xE001), 0);
}

int Speech_UnkE006()
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(7, 0, 0xE006), 0);
}

int Speech_Unk4000(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4000), 2, parm1, parm2);
}

int Speech_Unk4001(int parm1, int parm2, int parm3, int parm4)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4001), 4, parm1, parm2, parm3, parm4);
}

int Speech_Unk4002(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4002), 2, parm1, parm2);
}

int Speech_Unk4004(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4004), 2, parm1, parm2);
}

int Speech_Unk4006(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4006), 1, parm1);
}

int Speech_Unk4007(int parm1, int parm2)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4007), 2, parm1, parm2);
}

int Speech_Unk4008(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(2, 0, 0x4008), 1, parm1);
}

int Speech_UnkA002(int parm1)
{
    return gSPCH_AddEvent(iSPCH_PackEventSpec(5, 0, 0xA002), 1, parm1);
}
