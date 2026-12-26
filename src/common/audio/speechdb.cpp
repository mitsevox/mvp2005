// The database that decides which line the commentators may say when. The file's name is ours.
#include "common/audio/speechdb.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "gc/exception/gameloop.h"
#include "common/audio/audio.h"
#include "common/audio/speechparms.h"
#include "common/audio/speechstate.h"
#include "common/audio/entryring.h"

extern "C" int ReportDebugMessage(const char* format, ...);
void LoadSpeechArchive(const char* path);
void ReleaseSpeechArchive();

// EA's names of the spoken lines, by their numbers. Nothing reads them.
const char* gSpeechEventNames[] = {
    "2_out_hit",
    "3_outs_in_row",
    "3rd_out_ends_bttm_of_inning",
    "3rd_out_ends_top_of_inning",
    "7th_inning_stretch",
    "ARDgtRctMdBstEjct",
    "ARDgtRctMdBstNEjct",
    "ARDgtRctMdPnltyEjct",
    "ARDgtRctMdPnltyNEjct",
    "ARMngApprchUmp",
    "ARMngArgsDscsnEjct",
    "ARMngArgsDscsnNEjct",
    "ARMngArgsDsgrmEjct",
    "ARMngArgsDsgrmNEjct",
    "ARMngArgsFghtEjct",
    "ARMngArgsFghtNEjct",
    "EA_promo",
    "Walk_Pitch_was_Corner_strike",
    "Walk_Pitch_was_High_low_strike",
    "announcer_intro",
    "announcer_intro_allstar_game",
    "announcer_intro_playoff",
    "approach_save_milestone",
    "backhanded_catch",
    "bad_swing_cc",
    "balk",
    "ball_LTT",
    "ball_LTT_Pitcher",
    "ball_LTT_batter",
    "ball_bounces_off_player",
    "ball_cc",
    "ball_cc_batter",
    "ball_cc_pitcher",
    "ball_drifts_foul",
    "ball_dropped_runner_safe",
    "ball_hits_wall",
    "ball_just_foul_of_pole",
    "ball_just_hr_of_pole",
    "ball_lands_fair",
    "ball_lands_fair_barley",
    "ball_lands_foul",
    "ball_lands_foul_LTT",
    "ball_lands_foul_barley",
    "ball_level_1",
    "ball_level_1_batter",
    "ball_level_1_pitcher",
    "ball_short_of_wall",
    "ball_short_of_wall_cc",
    "ball_tipped_off_glove",
    "ball_tipped_off_glove_cc",
    "ball_w_checked_swing",
    "ball_wcheckswing_cc",
    "bases_and_outs",
    "batted_ball_hits_runner",
    "batterCurrentSeasonStat",
    "batterPreviousSeasonStat",
    "batter_accolade",
    "batter_current_2b",
    "batter_current_3b",
    "batter_current_avg_hr_rbi",
    "batter_current_hits",
    "batter_current_runs_scored",
    "batter_current_stolen_bases",
    "batter_footspeed",
    "batter_footspeed_cc",
    "batter_hits_and_at_bats",
    "batter_hits_in_game",
    "batter_intro",
    "batter_intro_cc",
    "batter_intro_gleadoff",
    "batter_intro_w_hits_atbats",
    "batter_intro_w_solo_stat",
    "batter_previous_avg_hr_rbi",
    "batting_order",
    "bean",
    "bean_almost_cc",
    "bean_cc",
    "blowout",
    "bobble",
    "bobble_for_error",
    "broken_bat_cc",
    "bunt",
    "buntUnsuccessfulRnrNoAdvnc_cc",
    "bunt_cc",
    "bunt_for_hit_bunter_putout_cc",
    "bunt_pre_cc",
    "bunt_pre_pitcher_at_bat_cc",
    "bunt_pstply",
    "bunt_rnnr_out",
    "bunt_unsuccessful_rnr_no_advnc",
    "bunt_with_putout",
    "bunt_withdrawn",
    "bunting_ability",
    "bunting_strikeout_cc",
    "catch_barehanded",
    "catch_bouncing_ball",
    "catch_for_out",
    "catch_for_out_at_wall",
    "catch_for_out_cc",
    "catch_for_out_cc_Batter",
    "catch_for_out_cc_Fielder",
    "catch_for_out_difficult",
    "catch_for_out_difficult_cc",
    "catch_for_out_easy",
    "catch_for_out_foul",
    "catch_for_out_foul_difficult",
    "catch_for_out_nomove_cc",
    "catch_for_out_not",
    "catcher_blocks_pitch",
    "charge_mound",
    "closer_pitches_2nd_inning_cc",
    "collision",
    "collision_ball_in",
    "collision_ball_out",
    "collision_runner_out_cc",
    "collision_runner_safe_cc",
    "contact_hitter",
    "count",
    "count_postpitch_LTT",
    "cyYoungAward",
    "cycle_pre_cc",
    "defensive_alignment",
    "diving_catch",
    "diving_catch_cc",
    "diving_catch_not",
    "diving_catch_not_cc",
    "double",
    "double_cc",
    "double_cc_batter",
    "double_cc_fielder",
    "double_cc_pitcher",
    "double_excited",
    "double_groundrule",
    "double_groundrule_cc",
    "double_rbi",
    "double_rbi_cc",
    "double_steal_with_single_putout",
    "double_werror_cc",
    "doubleplay",
    "doubleplay_cc",
    "doubleplay_excited",
    "doubleplay_pre_cc",
    "doubleplay_stat",
    "dropped_ball",
    "ejection",
    "error",
    "error_cc",
    "error_stat",
    "error_throw_cc",
    "excessive_pickoff_attempt",
    "field_groundball",
    "field_groundball_for_out_cc",
    "fielder_positioning",
    "fielder_ready_to_catch_hit_ball",
    "fielders_choice",
    "final_out",
    "final_score",
    "firmament_opacity_comment",
    "first_pitch_of_game",
    "first_pitch_of_game_ball",
    "first_pitch_of_game_strike",
    "first_run_of_game",
    "fldrMovesToCtchHitBllDiff",
    "fldrMovesToCtchHitBllEasy",
    "foot_off_bag_catch",
    "force_out",
    "force_out_excited",
    "foul_catchable",
    "foul_cc",
    "foul_multi_w2strikes_cc",
    "foul_obvious",
    "foul_obvious_LTT",
    "foul_off_catcher",
    "foul_off_foot",
    "foul_pop",
    "foul_tip",
    "game_ending_homerun",
    "game_win_series",
    "grandslam",
    "grandslam_cc",
    "hit",
    "hit_LTT",
    "hit_and_run_cc",
    "hit_and_run_no_hit_batter_cc",
    "hit_and_run_not_cc",
    "hit_and_run_pre_cc",
    "hit_ball_gets_through_infield",
    "hit_ball_passes_fielder",
    "hit_behind_runner_cc",
    "hit_broken_bat",
    "hit_by_pitch_injury_cc",
    "hit_by_pitch_stat",
    "hit_catchable",
    "hit_catchable_excited",
    "hit_cc",
    "hit_excited",
    "hit_for_cycle_cc",
    "hit_not_cc",
    "hit_not_off_bad_pitch_cc",
    "hit_off_bad_pitch_cc",
    "hit_outcome_prediction",
    "hit_outcome_prediction_excited",
    "hit_potential_hr",
    "hit_potential_hr_foul",
    "hit_scores_walk_cc",
    "hit_uncatchable",
    "hit_uncatchable_LTT",
    "hit_uncatchable_excited",
    "hitless_inning",
    "hits_and_runs",
    "homerun_robbing_catch",
    "hr",
    "hr_back_to_back_cc",
    "hr_cc",
    "hr_in_game_stat_cc",
    "hr_inside_park",
    "hr_inside_park_cc",
    "hr_inside_park_werror_cc",
    "hr_obvious",
    "hr_obvious_cc",
    "hr_off_1st_pitch_cc",
    "hr_off_pole",
    "hr_off_pole_cc",
    "incoming_player_comment_cc",
    "infield_fly",
    "infield_fly_out_cc",
    "injury",
    "jumping_catch",
    "long_at_bat",
    "many_balls_cc_catcher",
    "many_balls_cc_pitcher",
    "milestone",
    "mnyPtchsOfSameType",
    "mnyPtchsOfSameTypePstBall",
    "mnyPtchsOfSameTypePstStrk",
    "mound_visit",
    "mound_visit_effectiveness",
    "mow_pattern_comment",
    "multi_runner_tagup",
    "no_hitter",
    "no_hitter_possible",
    "no_hitter_possible_cc",
    "on_deck",
    "on_deck_cc",
    "out_called_safe_cc",
    "out_which_forces_extra_innings",
    "outfielder_arm_power",
    "outgoing_player_comment_cc",
    "over_shoulder_catch",
    "passed_ball_strike_3",
    "penultimate_inning",
    "penultimate_inning_cc",
    "penultimate_out",
    "penultimate_worldSeriesWin",
    "perfect_game_cc",
    "phase1_pitcher_comment",
    "picked_off",
    "picked_off_excited",
    "pickoff_attempt",
    "pickoff_attempt_catcher_cc",
    "pickoff_attempt_cc",
    "pitch_intro_LTT",
    "pitch_intro_level_1",
    "pitcherArmAngle",
    "pitcherBBper9innings",
    "pitcherBestPitch",
    "pitcherERA",
    "pitcherInningsandAverages",
    "pitcherKinSeason",
    "pitcherKper9Innings",
    "pitcherNumberofGoodPitches",
    "pitcherNumberofPitches",
    "pitcherPitchList",
    "pitcherRatedPitch",
    "pitcherSize",
    "pitcherStamina",
    "pitcherWinsandLosses",
    "pitcher_batting",
    "pitcher_catches_comebacker",
    "pitcher_reaches_7th_inning",
    "pitcher_vrs_8th_hitter",
    "pitcher_vrs_pitcher_cc",
    "pitcher_warmup",
    "pitchersYearsInLeague",
    "pitchout",
    "player_fails_fundamentals_cc",
    "pregame_analysis",
    "ptcom_no_stuff_cc",
    "ptcom_stuff_cc",
    "putout_difficult",
    "putout_easy",
    "putout_unsucessful",
    "rbi_stat",
    "reach_via_wildpitch",
    "replay",
    "rnnr_advncs_via_wild_pitch",
    "rnnrs_advnc_scr_via_wild_pitch",
    "rnnrs_advnc_via_wild_pitch",
    "rolaidsReliefAward",
    "round_base",
    "run_moves_cc",
    "rundown",
    "rundown_out_cc",
    "runner_advances_from_1b_to_3b",
    "runner_advances_from_2b_to_hp",
    "runner_retreats",
    "runner_stops",
    "runner_takes_extra_base_cc",
    "runner_takes_extra_base_not_cc",
    "running_catch",
    "running_catch_cc",
    "runs_allowed_stat",
    "runscore",
    "runscore_2nd_or_3rd_in_play",
    "runscore_bb",
    "runscore_go_ahead",
    "runscore_ibb",
    "runscore_post_play",
    "runscore_tie",
    "runscore_via_wild_pitch",
    "sacfly",
    "sacfly_cc",
    "sacfly_not_cc",
    "sacfly_not_wout_cc",
    "sacfly_pre_cc",
    "sacfly_runscore",
    "safe_call",
    "safe_call_excited",
    "safe_call_more_than_one_runner",
    "safe_called_out_cc",
    "saving_pitcher",
    "score_cc",
    "score_team_catches_up_cc",
    "score_team_increases_lead_cc",
    "score_team_leads",
    "score_team_trails",
    "scoring_opportunity_cc",
    "send_runner_cc",
    "single_cc",
    "single_excited",
    "single_infield",
    "single_infield_clsply_cc",
    "single_infield_nothrow_cc",
    "single_rbi",
    "single_stat",
    "single_via_checkswing_cc",
    "single_via_checkswing_w_rnnr_cc",
    "slide_to_kill_doubleplay",
    "slide_to_kill_dp_bad_throw",
    "slide_to_kill_dp_no_throw",
    "slide_to_kill_dp_unsuccessful",
    "sliding_catch",
    "sngl",
    "stadium_fly_in",
    "starting_lineup_away_team",
    "starting_lineup_home_team",
    "starting_pitcher_intro",
    "starting_pitcher_intro_awytm",
    "steal_attempt",
    "steal_attempt_2_runners",
    "steal_pre_cc",
    "stolen_base",
    "stolen_base_bigleadoff_cc",
    "stolen_base_cc",
    "stolen_base_dblstl",
    "stolen_base_stat_cc",
    "stolen_base_stat_ptchr",
    "stolen_base_stat_rnnr",
    "stolen_base_unsuccessful_cc",
    "stolen_base_wno_throw",
    "strike_LTT",
    "strike_LTT_batter",
    "strike_LTT_pitcher",
    "strike_cc",
    "strike_cc_batter",
    "strike_cc_pitcher",
    "strike_failed_checkswing",
    "strike_fouled_bunt_cc",
    "strike_level_1",
    "strike_level_1_batter",
    "strike_level_1_pitcher",
    "strike_misexecuted_swing_cc",
    "strike_missed_bunt",
    "strike_obvious_ball",
    "strike_wcheckswing_cc",
    "strikeout_3pitch_cc",
    "strikeout_3pitch_level_1",
    "strikeout_cc",
    "strikeout_cc_pitcher",
    "strikeout_foul_bunt",
    "strikeout_foul_bunt_cc",
    "strikeout_foul_tip",
    "strikeout_from_ahead_cc",
    "strikeout_from_behind_cc",
    "strikeout_level_1",
    "strikeout_level_1_batter",
    "strikeout_level_1_pitcher",
    "strikeout_on_obvious_ball_cc",
    "strikeouts_in_game",
    "strikeouts_in_game_batter_cc",
    "strikeouts_in_season_pitcher_cc",
    "strkeout_cc_batter",
    "substitutionHndnsMtchup",
    "substitutionHndnsMtchup_cc",
    "substitution_batter",
    "substitution_doubleswitch",
    "substitution_fielder",
    "substitution_multiplayer",
    "substitution_pitcher",
    "substitution_runner",
    "success_vrs_left_handers",
    "success_vrs_right_handers",
    "switch_hitters_best_side",
    "tagged_out",
    "tagged_out_excited",
    "tagged_out_in_rundown",
    "tagup",
    "team_in_first_place_cc",
    "team_in_last_place_cc",
    "team_leads_cc",
    "team_matchup",
    "team_matchup_playoff",
    "team_trails_cc",
    "temperature_comment",
    "throw_1b_to_pitcher",
    "throw_bad_for_out_cc",
    "throw_base_to_base",
    "throw_beats_steal_cc",
    "throw_catcher_to_base",
    "throw_cutoff_for_out_cc",
    "throw_cutoff_to_base",
    "throw_for_out_cc",
    "throw_misses_fielder",
    "throw_outfldr_to_base",
    "throw_outfldr_to_cutoff",
    "too_many_balls_cc",
    "too_many_mistake_pitches_cc",
    "too_many_walks_cc",
    "triple",
    "triple_bad_fielding",
    "triple_cc",
    "triple_excited",
    "triple_rbi",
    "triple_slowrunner",
    "triple_werror_cc",
    "tripleplay",
    "tripleplay_cc",
    "ump_swing_check",
    "underperforming_batter",
    "unsuccessful_squeezeplay",
    "walk",
    "walk_1stpitch_ball_cc",
    "walk_1stpitch_strike_cc",
    "walk_4_pitch",
    "walk_after_many_pitches_cc",
    "walk_cc",
    "walk_intentional",
    "walk_intentional_cc",
    "walk_leadoff_batter",
    "walks_pitcher_multi_cc",
    "walks_stat",
    "walks_stat_cc",
    "wall_climbing_catch_cc",
    "warning",
    "wild_pitch",
    "wild_pitch_ball_to_backstop",
    "wind_comment",
    "winning_loosing_pitcher",
    "wins_in_row_post",
    "wins_in_row_pre",
    "world_series_ending_homerun",
    "wrigley_groundrule_double",
    "SPEECH_EVENTS_NUM",
    "SPEECH_EVENT_START_PLAY",
    "SPEECH_EVENT_AFTER_AUTO_PLAY",
};

static const char* gSpeechDBPath = "AUDIO/SPEECHDB/SPEECHDB.BIG";

// Allocates the backing entries before initializing their slot indexes.
EntryRing::EntryRing(unsigned int capacity)
{
    mCapacity = capacity;
    mWrite = 0;
    mRead = 0;
    mpEntries = new ((cMemHeap*)0) RingEntry[capacity];
    MEM_validateclasses();
    Reset();
}

// The ring owns its backing array independently of the receiver's lifetime.
EntryRing::~EntryRing()
{
    if (mpEntries) {
        delete[] mpEntries;
        mpEntries = 0;
    }
}

// Empties the history. Every entry keeps its place, and has no event.
void EntryRing::Reset()
{
    mWrite = 0;
    mRead = 0;
    for (unsigned int i = 0; i < mCapacity; i++) {
        mpEntries[i].Clear(i);
    }
}

// Inserting into a full history discards its oldest entry.
void EntryRing::Append(float timestamp, int key)
{
    mpEntries[mWrite].Set(timestamp, key);
    mWrite = (mWrite + 1) % mCapacity;
    if (mWrite == mRead) {
        mRead = (mWrite + 1) % mCapacity;
    }
}

// The newest entry is immediately before the next insertion slot.
RingEntry* EntryRing::Latest()
{
    RingEntry* entry = 0;
    if (HasEntries()) {
        entry = At(GetIndexBefore(mWrite));
    }
    return entry;
}

// The read cursor marks the oldest entry still in the history.
RingEntry* EntryRing::Oldest()
{
    RingEntry* entry = 0;
    if (HasEntries()) {
        entry = At(mRead);
    }
    return entry;
}

// Before the write cursor wraps, only the interval between the two cursors is addressable.
RingEntry* EntryRing::At(unsigned int index)
{
    RingEntry* entry = 0;
    bool valid;
    if (mWrite < mRead) {
        valid = index < mCapacity;
    } else {
        valid = index < mWrite && index >= mRead;
    }
    if (valid) {
        entry = &mpEntries[index];
    }
    return entry;
}

// An entry carries its slot index so the scan can step back across the wrap.
RingEntry* EntryRing::Previous(const RingEntry* entry)
{
    RingEntry* previous = 0;
    if (entry && mWrite != mRead) {
        previous = At(GetIndexBefore(entry->mIndex));
    }
    return previous;
}

// Search backward from a supplied slot or the newest entry, stopping at the read cursor.
RingEntry* EntryRing::FindLatest(int key, const unsigned int* firstIndex)
{
    RingEntry* entry = Latest();
    if (HasEntries()) {
        if (firstIndex) {
            entry = At(*firstIndex);
        }
        RingEntry* oldest = Oldest();
        while (entry && entry->mKey != key && entry != oldest) {
            entry = Previous(entry);
        }
        if (entry && entry->mKey != key) {
            entry = 0;
        }
    }
    return entry;
}

// The part of the history to search for the play that is on: from the newest entry back to the last play that was
// left to the computer, or, without one, to the last start of a play. When the newest entry is itself such a play,
// the search starts before it. An empty history goes the same way and is read through a null pointer.
void EntryRing::FindPlayRange(RingEntry** stop, RingEntry** current)
{
    *stop = 0;
    *current = Latest();
    if (*current && (*current)->mKey != SPEECH_EVENT_AFTER_AUTO_PLAY) {
        *stop = FindLatest(SPEECH_EVENT_AFTER_AUTO_PLAY, 0);
    } else {
        unsigned int previous = GetIndexBefore((*current)->mIndex);
        *stop = FindLatest(SPEECH_EVENT_AFTER_AUTO_PLAY, &previous);
    }
    if (!*stop) {
        *stop = FindLatest(SPEECH_EVENT_START_PLAY, 0);
    }
}

// Searches backward from the current position through the boundary entry, inclusive.
RingEntry* EntryRing::FindInLatestRange(int key)
{
    RingEntry* stop;
    RingEntry* current;
    FindPlayRange(&stop, &current);
    while (current && current->mKey != key && current != stop)
        current = Previous(current);
    if (current && current->mKey != key)
        current = 0;
    return current;
}

EntryRing* gSaidLineHistory;
EntryRing* gSpeechEventHistory;

// Notes when a line was said, in the game's seconds.
void RecordSpeechEvent(int event)
{
    if (gSpeechEventHistory) {
        gSpeechEventHistory->Append(gFirstGameLoop->mScenes[0]->GetFrameTime(), event);
    }
}

// Both histories must be clear of the requested key.
bool IsKeyAbsentFromHistories(int key)
{
    bool found = false;
    if (gSaidLineHistory->FindLatest(key, 0) || gSpeechEventHistory->FindLatest(key, 0)) {
        found = true;
    }
    return !found;
}

// The number that the database has for each event of SpeechEvent.
unsigned short gSpeechEventIds[SPEECH_EVENTS_NUM] = {
    1466, 779, 789, 788, 446, 1742, 1743, 1745, 1744, 1741, 1736, 1746,
    1739, 1737, 1740, 1738, 884, 1696, 1697, 1845, 1842, 1843, 1826, 1638,
    1841, 1125, 1701, 1703, 1705, 1126, 1597, 1374, 1144, 1053, 1193, 869,
    1259, 1054, 819, 1261, 860, 1715, 867, 1607, 1375, 683, 868, 906,
    1431, 1593, 1417, 1459, 1728, 1163, 1388, 1389, 1376, 1395, 1397, 1392,
    1402, 1404, 1406, 1377, 1672, 1663, 1665, 1103, 976, 871, 1410, 1411,
    1834, 1461, 685, 1058, 889, 968, 1165, 1594, 950, 48, 1650, 890,
    1645, 995, 1015, 1022, 1169, 1170, 1647, 1150, 1378, 1648, 1141, 1017,
    780, 1235, 365, 1621, 1620, 784, 887, 1612, 1614, 1615, 907, 1018,
    1256, 1240, 974, 1174, 1175, 1176, 975, 134, 1379, 1726, 1724, 1342,
    1190, 1700, 1631, 1635, 1640, 1641, 798, 893, 1717, 1716, 1731, 856,
    844, 714, 515, 894, 1642, 895, 777, 909, 835, 994, 1486, 117,
    1128, 678, 717, 1485, 888, 129, 1021, 914, 961, 967, 840, 785,
    505, 1414, 861, 1445, 1444, 1462, 957, 1679, 1630, 775, 838, 1596,
    1473, 1454, 818, 1714, 1435, 1255, 848, 1129, 1674, 882, 1683, 1684,
    1732, 1734, 901, 902, 998, 997, 1060, 859, 996, 1243, 1164, 969,
    756, 852, 1472, 1733, 569, 1032, 1045, 1046, 1055, 1222, 854, 855,
    897, 817, 1718, 851, 1229, 1727, 1628, 846, 467, 265, 1484, 422,
    264, 900, 849, 1047, 1463, 977, 905, 1654, 1179, 911, 1750, 1627,
    1162, 1602, 1601, 1135, 1606, 1604, 1605, 1443, 1195, 1416, 393, 1152,
    959, 1490, 1470, 1124, 1448, 787, 1432, 1655, 1626, 1298, 966, 1038,
    786, 1806, 973, 1332, 772, 839, 115, 1272, 922, 1709, 44, 1344,
    1367, 1362, 1836, 1365, 1369, 1366, 1351, 1357, 1364, 1360, 1347, 1346,
    1353, 1380, 1808, 971, 1441, 1440, 1180, 1350, 453, 1059, 991, 1186,
    1185, 842, 841, 132, 972, 1138, 1034, 1421, 1424, 1423, 1348, 1035,
    896, 1131, 912, 1139, 1140, 1056, 1132, 1051, 1052, 1625, 1634, 556,
    133, 834, 388, 389, 1234, 873, 390, 1422, 955, 947, 948, 986,
    1001, 956, 106, 832, 1241, 1447, 881, 1039, 1040, 1057, 768, 1753,
    1003, 999, 263, 857, 845, 898, 899, 514, 1041, 1456, 1457, 1183,
    1225, 1224, 1223, 1623, 671, 1847, 1699, 1698, 993, 1071, 748, 831,
    1000, 917, 920, 919, 953, 1481, 1685, 875, 910, 945, 1702, 1707,
    1706, 1598, 1371, 1148, 1133, 1690, 1608, 1372, 464, 1455, 942, 1182,
    1460, 926, 862, 1600, 928, 830, 933, 1048, 932, 931, 1609, 1370,
    915, 622, 559, 1644, 1661, 1719, 1657, 1658, 1651, 1656, 1652, 1252,
    1247, 1653, 1383, 1384, 1387, 771, 837, 776, 95, 574, 1643, 1729,
    1846, 1844, 1730, 1415, 1425, 924, 814, 923, 813, 925, 812, 921,
    447, 805, 916, 1438, 1437, 1439, 516, 1837, 903, 858, 796, 1835,
    904, 778, 276, 1173, 1172, 1649, 690, 940, 939, 791, 1013, 692,
    790, 793, 1747, 941, 877, 1478, 1632, 1477, 36, 1419, 1749, 880,
    1230, 1231, 1840, 1838,
};

// EA's names for the entries of the other lists, in the game's order, as the files have them.
const char* gVirtualSpeechEventNames[NUM_VIRTUAL_SPEECH_EVENTS] = {
    "\"outfielder_arm_power_right\"",
    "\"outfielder_arm_power_center\"",
    "\"outfielder_arm_power_left\"",
    "\"bunt_pre_cc_1\"",
    "\"bunt_pre_cc_2\"",
    "\"hit_behind_runner_cc_offence\"",
    "\"hit_behind_runner_cc_defence\"",
    "\"steal_pre_cc_base_stealing\"",
    "\"steal_pre_cc_offence\"",
    "\"sacfly_pre_cc\"",
    "\"hit_by_ptch\"",
    "\"bunt for hit bunter putout cc\"",
    "\"bunt runner out\"",
    "\"bunt with putout\"",
    "\"wild pitch\"",
    "\"batterCurrentSeasonStat\"",
    "\"batterPreviousSeasonStat\"",
    "\"general run scored cc\"",
    "\"general catch for out cc\"",
    "\"home plate collision cc\"",
    "\"general sacrifice fly cc\"",
    "\"general stealing cc\"",
    "\"general strikeout cc\"",
    "\"pitcher three hundred strikeouts in season\"",
    "\"no hitter possible\"",
    "\"misexecuted swing intent\"",
    "\"general hit and outcome cc\"",
    "\"general forced or tagged out cc\"",
    "\"general picked off cc\"",
    "\"all post play cc\"",
    "\"general doubleplay cc\"",
    "\"general hit by pitch cc\"",
    "\"infldr_err_catch\"",
    "\"batter_prev_stolen_bases\"",
    "\"pitch_intro_level_1\"",
    "\"pitch_intro_LTT\"",
    "\"batter_footspeed\"",
    "\"general fielding hit ball cc\"",
    "\"general bunting cc\"",
    "\"strikeout focus on batter\"",
    "\"strikeout focus on pitcher\"",
    "\"all runner advancing cc\"",
    "\"general walk cc\"",
    "\"strike focus on pitcher\"",
    "\"strike focus on batter\"",
    "\"strike ltt focus on pitcher\"",
    "\"strike ltt focus on batter\"",
    "\"strikeout cc focus on batter\"",
    "\"strikeout cc focus on pitcher\"",
    "\"ball focus on pitcher\"",
    "\"ball focus on batter\"",
    "\"ball ltt focus on pitcher\"",
    "\"ball ltt focus on batter\"",
    "\"ball cc focus on batter\"",
    "\"ball cc focus on pitcher\"",
    "\"strike cc focus on batter\"",
    "\"strike cc focus on pitcher\"",
    "\"strikeout missed bunt\"",
    "\"general safe in replay cc\"",
    "\"general RBI cc\"",
    "\"general run scored in replay cc\"",
    "\"pitcher rated pitch\"",
    "\"pitcher best pitch\"",
    "\"pitcher pitch list\"",
    "\"phase one pitcher comment\"",
    "\"pitcherERA\"",
    "\"batter prev avg hr rbi\"",
    "\"count\"",
    "\"count ltt\"",
    "\"general cutoff play no out cc\"",
    "\"batter_current_2b\"",
    "\"batter_current_3b\"",
    "\"batter_current_hits\"",
    "\"batter_current_runs_scored\"",
    "\"batter_current_stolen_bases\"",
    "\"batter_current_avg_hr_rbi\"",
};

const char* gSpeechTriggerNames[NUM_SPEECH_TRIGGERS] = {
    "\"after foul\"",
    "\"before 1st pitch\"",
    "\"after ball\"",
    "\"after strike\"",
    "\"after strikeout\"",
    "\"after pitcher intro\"",
    "\"start of play\"",
    "\"strikeout\"",
    "\"strike\"",
    "\"during hit isolation AR\"",
    "\"during misexecuted swing AR\"",
    "\"during check-swing contact AR\"",
    "\"during homerun (watching ball) AR\"",
    "\"during homerun (watching batter) AR\"",
    "\"during close out at first AR\"",
    "\"during close out at second AR\"",
    "\"during close out at third AR\"",
    "\"during close out at home AR\"",
    "\"during spectacular catch AR\"",
    "\"during strikeout (watching batter) AR\"",
    "\"during strikeout (watching pitcher) AR\"",
    "\"during strikeout looking - corner pitch AR\"",
    "\"during walk - corner pitch AR\"",
    "\"during pitcher catches comebacker AR\"",
    "\"during pitcher misses comebacker AR\"",
    "\"during pitcher gets batter out AR\"",
    "\"during infielder fields ball AR\"",
    "\"during infielder fields ball and throws AR\"",
    "\"during fielder catching AR\"",
    "\"during standard double play AR\"",
    "\"during steal second AR\"",
    "\"during steal third AR\"",
    "\"during steal home AR\"",
    "\"during home plate collision AR\"",
    "\"during hit by pitch AR\"",
    "\"during wild pitch AR\"",
    "\"during sacrifice fly AR\"",
    "\"during sacrifice bunt AR\"",
    "\"during bunt for base hit AR\"",
    "\"during full play AR\"",
    "\"during first of two part full play AR\"",
    "\"during second of two part full play AR\"",
    "\"after bunt\"",
    "\"during pitcher hit by comebacker AR\"",
    "\"after out in play\"",
    "\"ball\"",
    "\"during generic strikeout AR\"",
    "\"during close safe at first AR\"",
    "\"during close safe at second AR\"",
    "\"during close safe at third AR\"",
    "\"during close safe at home AR\"",
    "\"during caught stealing second AR\"",
    "\"during caught stealing third AR\"",
    "\"during caught stealing home AR\"",
    "\"during doubleplay killed by slide AR\"",
    "\"during cutoff man for out AR\"",
    "\"during cutoff man no out AR\"",
    "\"pitch initiated\"",
    "\"during strikeout looking - high/low pitch AR\"",
    "\"during walk - high/low pitch AR\"",
    "\"widget\"",
    "\"bunt\"",
    "\"during RBI AR\"",
    "\"count\"",
};

const char* gSpeechCategoryNames[NUM_SPEECH_CATEGORIES] = {
    "\"environmental\"",
    "\"batter intro and attributes phase\"",
    "\"batter stats phase\"",
    "\"batter hot and cold zones phase\"",
    "\"pitcher intro phase\"",
    "\"pitcher stats and attributes phase\"",
    "\"pitcher individual pitches phase\"",
    "\"PBP\"",
    "\"informational\"",
    "\"ball is foul\"",
    "\"against lefty pitchers\"",
    "\"against righty pitchers\"",
    "\"switch hitting\"",
    "\"RBIs\"",
    "\"uses array banks\"",
    "\"pitcher batting\"",
    "\"current pitcher batting\"",
    "\"strategy\"",
    "\"no worky\"",
    "\"colour commentary\"",
};

const char* gSpeechConstraintNames[NUM_SPEECH_CONSTRAINTS] = {
    "\"batter is a pitcher\"",
    "\"batter is not a pitcher\"",
    "\"batter is a switch hitter\"",
    "\"left-handed pitcher\"",
    "\"right-handed pitcher\"",
    "\"great bunter batting\"",
    "\"once per play\"",
    "\"once per game\"",
    "\"two or three times per batter\"",
    "\"once per batter\"",
    "\"two or three times per pitcher\"",
    "\"once per pitcher\"",
    "\"temporarily disable\"",
    "\"current pitcher is batting\"",
    "\"stadium is open topped\"",
    "\"once per inning\"",
    "\"never plays\"",
    "\"runners in scoring position\"",
    "\"early in the game\"",
    "\"mid way through the game\"",
    "\"late in the game\"",
    "\"intentional walk\"",
    "\"play long at bat\"",
    "\"play too many mistake pitches cc\"",
    "\"once per at bat\"",
    "\"play on deck comment\"",
    "\"play too many balls cc\"",
    "\"play too many of pitch type\"",
    "\"dynasty mode active\"",
    "\"play bean almost cc\"",
    "\"play bunt pre cc 1\"",
    "\"play bunt pre cc 2\"",
    "\"play left fielder arm power\"",
    "\"play center fielder arm power\"",
    "\"play right fielder arm power\"",
    "\"play batter stats widget\"",
    "\"play batter hot and cold zones widget\"",
    "\"play pitcher stats and attributes widget\"",
    "\"play pitcher individual pitches widget\"",
    "\"play too many of pitch type post ball\"",
    "\"play too many of pitch type post strike\"",
    "\"play double play pre cc\"",
    "\"play hit and run pre cc\"",
    "\"play hit behind runner cc offence\"",
    "\"play hit behind runner cc defence\"",
    "\"play steal pre cc base stealing\"",
    "\"play steal pre cc offence\"",
    "\"play sacfly pre cc\"",
    "\"play scoring opportunity cc\"",
    "\"checked swing\"",
    "\"misexecuted swing\"",
    "\"no restart during play\"",
    "\"ball contacted bat\"",
    "\"ball passed through strike zone\"",
    "\"misexecuted pitch\"",
    "\"runner on first\"",
    "\"runner on second\"",
    "\"play penultimate inning\"",
    "\"max outs not reached\"",
    "\"no steal attempts in play\"",
    "\"no advances in play\"",
    "\"attempted bunt\"",
    "\"foul occurred\"",
    "\"batter swung at pitch\"",
    "\"batter did not swing at pitch\"",
    "\"three pitches thrown\"",
    "\"obvious ball\"",
    "\"did not attempt sacrifice bunt\"",
    "\"play strikeout many in game cc\"",
    "\"pitch intended to be strike\"",
    "\"pitch intended to be ball\"",
    "\"one out made in play\"",
    "\"no outs made in play\"",
    "\"two outs made in play\"",
    "\"replay showing bobbled catch\"",
    "\"replay showing barehanded catch\"",
    "\"replay showing missed catch\"",
    "\"replay showing tipped catch\"",
    "\"replay showing error catch\"",
    "\"replay showing no missed catches\"",
    "\"replay showing diving or sliding catch\"",
    "\"general\"",
    "\"specific\"",
    "\"real grass\"",
    "\"ball did not contact bat\"",
    "\"lead runner out\"",
    "\"any runner out\"",
    "\"no runners on base\"",
    "\"run scores in play\"",
    "\"batter is out\"",
    "\"third base runner is out\"",
    "\"bunt successful\"",
    "\"runners on base\"",
    "\"game not over\"",
    "\"no hitter possible\"",
    "\"game is tied\"",
    "\"top of inning\"",
    "\"bottom of inning\"",
    "\"in final inning\"",
    "\"batter struck out more than twice\"",
    "\"comebacker hit pitcher in head\"",
    "\"comebacker hit pitcher\"",
    "\"pitcher fielded hit ball\"",
    "\"non-pitcher fielded hit ball\"",
    "\"at least two balls\"",
    "\"less than two strikes\"",
    "\"three hundred ks in season\"",
    "\"cc did not just play\"",
    "\"more specific\"",
    "\"in bottom of inning\"",
    "\"in top of inning\"",
    "\"close game\"",
    "\"widget rating less important\"",
    "\"replay showing blown call by ump\"",
    "\"replay not showing blown call by ump\"",
    "\"first pitch of game\"",
    "\"dynasty mode inactive\"",
    "\"75 percent\"",
    "\"play generic ball pbp\"",
    "\"preintentional walk\"",
    "\"three times per game\"",
    "\"ball did not pass through strike zone\"",
    "\"smoking jacket active\"",
    "\"smoking jacket inactive\"",
    "\"batter played last season\"",
    "\"pitcher played last season\"",
    "\"last pitch close to upper edge\"",
    "\"last pitch close to lower edge\"",
    "\"last pitch close to inside corner\"",
    "\"last pitch close to outside corner\"",
    "\"poor batter once per pitcher per game\"",
    "\"walk will setup force play\"",
    "\"25 percent\"",
    "\"runners advanced in play\"",
    "\"focus on batter\"",
    "\"focus on pitcher\"",
    "\"starting pitcher\"",
    "\"current season pitcher comment valid\"",
    "\"current season pitcher comment invalid\"",
    "\"current season batter comment valid\"",
    "\"current season batter comment invalid\"",
    "\"general pitcher comment valid\"",
    "\"more than one inning in game\"",
    "\"not heart of the lineup\"",
    "\"less than two outs\"",
    "\"first pitch was strike\"",
    "\"first pitch was ball\"",
    "\"at least three strikeouts in game\"",
    "\"play world series penultimate inning\"",
    "\"play count\"",
    "\"play pitcher has no stuff\"",
    "\"play pitcher has his stuff\"",
    "\"batter footspeed\"",
    "\"widget rating more important\"",
    "\"regular season\"",
};

const char* gSpeechTrackerNames[NUM_SPEECH_TRACKERS] = {
    "\"total in current play\"",
    "\"total in current game\"",
    "\"total for each batter\"",
    "\"total for each pitcher\"",
    "\"total in current inning\"",
    "\"total for current at bat\"",
    "\"count\"",
};

// Return what is counted for a category, and report a category that the database does not count.
cPeriodSpeechTracker<SPEECH_PERIOD_PLAY>* cSpeechDB::GetPlayTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_PLAY);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_PLAY], gSpeechCategoryNames[category]);
    }
    return (cPeriodSpeechTracker<SPEECH_PERIOD_PLAY>*)tracker;
}

cPeriodSpeechTracker<SPEECH_PERIOD_GAME>* cSpeechDB::GetGameTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_GAME);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_GAME], gSpeechCategoryNames[category]);
    }
    return (cPeriodSpeechTracker<SPEECH_PERIOD_GAME>*)tracker;
}

cBatterSpeechTracker* cSpeechDB::GetBatterTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_BATTER);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_BATTER], gSpeechCategoryNames[category]);
    }
    return (cBatterSpeechTracker*)tracker;
}

cPitcherSpeechTracker* cSpeechDB::GetPitcherTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_PITCHER);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_PITCHER], gSpeechCategoryNames[category]);
    }
    return (cPitcherSpeechTracker*)tracker;
}

cPeriodSpeechTracker<SPEECH_PERIOD_INNING>* cSpeechDB::GetInningTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_INNING);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_INNING], gSpeechCategoryNames[category]);
    }
    return (cPeriodSpeechTracker<SPEECH_PERIOD_INNING>*)tracker;
}

cPeriodSpeechTracker<SPEECH_PERIOD_AT_BAT>* cSpeechDB::GetAtBatTracker(int category)
{
    cSpeechTracker* tracker = FindTracker(category, SPEECH_TRACKER_AT_BAT);
    if (!tracker) {
        ReportDebugMessage("SpeechDB error: Missing %s tracker for category: %s\n",
                    gSpeechTrackerNames[SPEECH_TRACKER_AT_BAT], gSpeechCategoryNames[category]);
    }
    return (cPeriodSpeechTracker<SPEECH_PERIOD_AT_BAT>*)tracker;
}

// Makes the tracker of one kind.
cSpeechTracker* CreateSpeechTracker(int kind)
{
    cSpeechTracker* tracker;
    switch (kind) {
    case SPEECH_TRACKER_PLAY:
        tracker = new ((cMemHeap*)0) cPeriodSpeechTracker<SPEECH_PERIOD_PLAY>;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_GAME:
        tracker = new ((cMemHeap*)0) cPeriodSpeechTracker<SPEECH_PERIOD_GAME>;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_BATTER:
        tracker = new ((cMemHeap*)0) cBatterSpeechTracker;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_PITCHER:
        tracker = new ((cMemHeap*)0) cPitcherSpeechTracker;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_INNING:
        tracker = new ((cMemHeap*)0) cPeriodSpeechTracker<SPEECH_PERIOD_INNING>;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_AT_BAT:
        tracker = new ((cMemHeap*)0) cPeriodSpeechTracker<SPEECH_PERIOD_AT_BAT>;
        MEM_validateclasses();
        return tracker;
    case SPEECH_TRACKER_COUNT:
        tracker = new ((cMemHeap*)0) cCountSpeechTracker;
        MEM_validateclasses();
        return tracker;
    }
    return 0;
}

cSpeechDB::cSpeechDB(Commentator* commentary)
    : mpCommentary(commentary),
      mTriggers(NUM_SPEECH_TRIGGERS),
      mCategories(NUM_SPEECH_CATEGORIES),
      mConstraints(NUM_SPEECH_CONSTRAINTS),
      mTrackerKinds(NUM_SPEECH_TRACKERS),
      mVirtualEvents(NUM_VIRTUAL_SPEECH_EVENTS),
      mEvents(SPEECH_EVENTS_NUM),
      mEventsAtTriggers(&mTriggers, &mEvents),
      mCategoriesOfEvents(&mEvents, &mCategories),
      mConstraintsOnCategories(&mCategories, &mConstraints),
      mTrackersOfCategories(&mCategories, &mTrackerKinds),
      mCategoriesOfVirtualEvents(&mVirtualEvents, &mCategories),
      mVirtualEventsAtTriggers(&mTriggers, &mVirtualEvents),
      mpTrackers(0)
{
    Reset();
    mpCandidates = new ((cMemHeap*)0) cSpeechCandidateList(40);
    mpRequests = new ((cMemHeap*)0) cSpeechRequestRing(20);
    gSaidLineHistory = new ((cMemHeap*)0) EntryRing(40);
    gSpeechEventHistory = new ((cMemHeap*)0) EntryRing(40);
    MEM_validateclasses();
    mLastIsVirtual = 0;
    mLastEvent = SPEECH_EVENTS_NUM;
    mLastVirtualEvent = NUM_VIRTUAL_SPEECH_EVENTS;
}

cSpeechDB::~cSpeechDB()
{
    if (mpCandidates) {
        delete mpCandidates;
        mpCandidates = 0;
    }
    if (mpRequests) {
        delete mpRequests;
        mpRequests = 0;
    }
    if (gSaidLineHistory) {
        delete gSaidLineHistory;
        gSaidLineHistory = 0;
    }
    if (gSpeechEventHistory) {
        delete gSpeechEventHistory;
        gSpeechEventHistory = 0;
    }
}

// Reads every table and makes the trackers.
void cSpeechDB::Load()
{
    mEvents.Load(gSpeechEventIds);
    LoadSpeechArchive(gSpeechDBPath);
    mTriggers.Load("EventTriggerTimes.csv", gSpeechTriggerNames);
    mCategories.Load("EventCategories.csv", gSpeechCategoryNames);
    mConstraints.Load("EventCategoryConstraints.csv", gSpeechConstraintNames);
    mTrackerKinds.Load("EventCategoryTrackers.csv", gSpeechTrackerNames);
    mVirtualEvents.Load("VirtualEvents.csv", gVirtualSpeechEventNames);
    mEventsAtTriggers.Load("EventsPlayedAtTriggerTimesPivot.csv");
    mCategoriesOfEvents.Load("EventsInCategoriesPivot.csv");
    mConstraintsOnCategories.Load("ConstraintsOnEventCategoriesPivot.csv");
    mTrackersOfCategories.Load("EventCategoriesTrackedByTrackersPivot.csv");
    mCategoriesOfVirtualEvents.Load("VirtualEventsInCategoriesPivot.csv");
    mVirtualEventsAtTriggers.Load("VirtualEventsPlayedAtTriggerTimesPivot.csv");
    ReleaseSpeechArchive();

    unsigned int count = mTrackersOfCategories.mNumValues;
    mpTrackers = new ((cMemHeap*)0) cSpeechTracker*[count];
    MEM_validateclasses();
    for (unsigned int i = 0; i < count; i++) {
        mpTrackers[i] = CreateSpeechTracker(mTrackersOfCategories.mpValues[i]);
    }
}

// The tracker of one kind for a category.
cSpeechTracker* cSpeechDB::FindTracker(int category, int kind)
{
    SpeechRange range = mTrackersOfCategories.mpRanges[category];
    for (int i = range.mFirst; i < range.mEnd; i++) {
        if (mTrackersOfCategories.mpValues[i] == kind) {
            return mpTrackers[i];
        }
    }
    return 0;
}

// Tracker traversal is available once the tracker array has been allocated.
bool cSpeechDB::HasTrackerStorage() const
{
    if (mpTrackers) {
        return true;
    }
    return false;
}

void cSpeechDB::Unload()
{
    unsigned int count = mTrackersOfCategories.mNumValues;
    for (unsigned int i = 0; i < count; i++) {
        if (mpTrackers[i]) {
            delete mpTrackers[i];
            mpTrackers[i] = 0;
        }
    }
    if (mpTrackers) {
        delete[] mpTrackers;
        mpTrackers = 0;
    }
    mTriggers.Unload();
    mCategories.Unload();
    mConstraints.Unload();
    mTrackerKinds.Unload();
    mVirtualEvents.Unload();
    mEvents.Unload();
    mEventsAtTriggers.Unload();
    mCategoriesOfEvents.Unload();
    mConstraintsOnCategories.Unload();
    mTrackersOfCategories.Unload();
    mCategoriesOfVirtualEvents.Unload();
    mVirtualEventsAtTriggers.Unload();
}

// Forgets all that was said, for a new game.
void cSpeechDB::Reset()
{
    if (HasTrackerStorage()) {
        unsigned int count = mTrackersOfCategories.mNumValues;
        for (unsigned int i = 0; i < count; i++) {
            mpTrackers[i]->Reset();
        }
        mIgnoreNext = 0;
        ResetHistories();
    }
}

// Says one line now, after its parameters are filled in.
void cSpeechDB::Say(SpeechRequest* request, PlayState* play)
{
    FillSpeechRequest(request, play);
    PlaySpeechRequest(request);
}

void cSpeechDB::ResetHistories()
{
    if (gSaidLineHistory) {
        gSaidLineHistory->Reset();
    }
    if (gSpeechEventHistory) {
        gSpeechEventHistory->Reset();
    }
}

void cSpeechDB::RecordPlay(int started)
{
    int event = SPEECH_EVENT_START_PLAY;
    if (!started) {
        event = SPEECH_EVENT_AFTER_AUTO_PLAY;
    }
    if (gSaidLineHistory) {
        gSaidLineHistory->Append(gFirstGameLoop->mScenes[0]->GetFrameTime(), event);
    }
    if (gSpeechEventHistory) {
        gSpeechEventHistory->Append(gFirstGameLoop->mScenes[0]->GetFrameTime(), event);
    }
}

// Counts a line that is said, for every tracker of its categories.
void cSpeechDB::OnEventSaid(int eventId)
{
    CommitSaidValues();
    if (!mEventsAtTriggers.IsLoaded() || !mEvents.HasId((unsigned short)eventId)) {
        return;
    }
    if (mIgnoreNext) {
        mIgnoreNext = 0;
        return;
    }

    SpeechEvent event = mEvents.GetIndex(eventId);
    int fromRequest = 0;
    SpeechCandidate* entry = mpRequests->Find(event);
    if (entry) {
        fromRequest = 1;
        mLastIsVirtual = entry->mRequest.mIsVirtual;
        mLastEvent = entry->mRequest.mEvent;
        mLastVirtualEvent = entry->mRequest.mVirtualEvent;
    } else {
        if (event == SPEECH_EVENT_batter_intro || event == SPEECH_EVENT_batter_intro_w_hits_atbats
            || event == SPEECH_EVENT_batter_intro_w_solo_stat) {
            mpCommentary->GetIntros()->MarkSaid();
        }
        mLastIsVirtual = 0;
        mLastVirtualEvent = NUM_VIRTUAL_SPEECH_EVENTS;
        mLastEvent = event;
    }
    if (gSaidLineHistory) {
        gSaidLineHistory->Append(gFirstGameLoop->mScenes[0]->GetFrameTime(), mLastEvent);
    }

    if (!entry || !entry->mRequest.mIsVirtual) {
        SpeechRange categories = mCategoriesOfEvents.mpRanges[event];
        for (int i = categories.mFirst; i < categories.mEnd; i++) {
            SpeechCategory category = mCategoriesOfEvents.mpValues[i];
            if (mCategoriesOfEvents.mpColumns->IsValid(category)) {
                SpeechRange kinds = mTrackersOfCategories.mpRanges[category];
                for (int j = kinds.mFirst; j < kinds.mEnd; j++) {
                    SpeechTrackerKind kind = mTrackersOfCategories.mpValues[j];
                    if (mTrackersOfCategories.mpColumns->IsValid(kind)) {
                        cSpeechTracker* tracker = FindTracker(category, kind);
                        if (tracker) {
                            if (fromRequest == 1) {
                                tracker->AddRequest(&entry->mRequest);
                            } else {
                                tracker->AddEvent(event);
                            }
                        }
                    }
                }
            }
        }
    } else {
        SpeechRange categories = mCategoriesOfVirtualEvents.mpRanges[entry->mRequest.mVirtualEvent];
        for (int i = categories.mFirst; i < categories.mEnd; i++) {
            SpeechCategory category = mCategoriesOfVirtualEvents.mpValues[i];
            if (mCategoriesOfVirtualEvents.mpColumns->IsValid(category)) {
                SpeechRange kinds = mTrackersOfCategories.mpRanges[category];
                for (int j = kinds.mFirst; j < kinds.mEnd; j++) {
                    SpeechTrackerKind kind = mTrackersOfCategories.mpValues[j];
                    if (mTrackersOfCategories.mpColumns->IsValid(kind)) {
                        cSpeechTracker* tracker = FindTracker(category, kind);
                        if (tracker) {
                            tracker->AddRequest(&entry->mRequest);
                        }
                    }
                }
            }
        }
    }
    if (entry) {
        mpRequests->RemoveThrough(entry);
    }
}

// Tells every tracker that a period starts.
void cSpeechDB::StartPeriod(int period)
{
    unsigned int count = mTrackersOfCategories.mNumValues;
    for (unsigned int i = 0; i < count; i++) {
        mpTrackers[i]->OnStartPeriod(period);
    }
}

// Rates a line about a number of the batter's, for which the constraints are not enough. In this game such
// a line never fits.
SpeechCandidate cSpeechDB::RateEvent(SpeechEvent event, int trigger, PlayState* play)
{
    SpeechCandidate candidate(gNoSpeechRequest, 0.0f);
    switch (event) {
    case SPEECH_EVENT_batter_accolade:
        candidate.mScore = 0.0f;
        return candidate;
    case SPEECH_EVENT_batterCurrentSeasonStat:
        candidate.mScore = 0.0f;
        return candidate;
    case SPEECH_EVENT_batterPreviousSeasonStat:
        candidate.mScore = 0.0f;
        return candidate;
    default:
        candidate.mScore = 0.0f;
        return candidate;
    }
}

// The score that one constraint allows for a line of this category.
float cSpeechDB::CheckConstraint(int trigger, int category, int constraint, PlayState* play)
{
    switch (constraint) {
    case SPEECH_CONSTRAINT_BATTER_IS_A_PITCHER:
        return BatterIsAPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_IS_NOT_A_PITCHER:
        return BatterIsNotAPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_IS_A_SWITCH_HITTER:
        return BatterIsASwitchHitter(trigger, category, play);
    case SPEECH_CONSTRAINT_LEFT_HANDED_PITCHER:
        return LeftHandedPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_RIGHT_HANDED_PITCHER:
        return RightHandedPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_GREAT_BUNTER_BATTING:
        return GreatBunterBatting(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_PLAY:
        return OncePerPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_GAME:
        return OncePerGame(trigger, category, play);
    case SPEECH_CONSTRAINT_TWO_OR_THREE_TIMES_PER_BATTER:
        return TwoOrThreeTimesPerBatter(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_BATTER:
        return OncePerBatter(trigger, category, play);
    case SPEECH_CONSTRAINT_TWO_OR_THREE_TIMES_PER_PITCHER:
        return TwoOrThreeTimesPerPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_PITCHER:
        return OncePerPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_TEMPORARILY_DISABLE:
        return TemporarilyDisable(trigger, category, play);
    case SPEECH_CONSTRAINT_CURRENT_PITCHER_IS_BATTING:
        return CurrentPitcherIsBatting(trigger, category, play);
    case SPEECH_CONSTRAINT_STADIUM_IS_OPEN_TOPPED:
        return StadiumIsOpenTopped(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_INNING:
        return OncePerInning(trigger, category, play);
    case SPEECH_CONSTRAINT_NEVER_PLAYS:
        return NeverPlays(trigger, category, play);
    case SPEECH_CONSTRAINT_RUNNERS_IN_SCORING_POSITION:
        return RunnersInScoringPosition(trigger, category, play);
    case SPEECH_CONSTRAINT_EARLY_IN_THE_GAME:
        return EarlyInTheGame(trigger, category, play);
    case SPEECH_CONSTRAINT_MID_WAY_THROUGH_THE_GAME:
        return MidWayThroughTheGame(trigger, category, play);
    case SPEECH_CONSTRAINT_LATE_IN_THE_GAME:
        return LateInTheGame(trigger, category, play);
    case SPEECH_CONSTRAINT_INTENTIONAL_WALK:
        return IntentionalWalk(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_LONG_AT_BAT:
        return PlayLongAtBat(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_TOO_MANY_MISTAKE_PITCHES_CC:
        return PlayTooManyMistakePitchesCc(trigger, category, play);
    case SPEECH_CONSTRAINT_ONCE_PER_AT_BAT:
        return OncePerAtBat(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_ON_DECK_COMMENT:
        return PlayOnDeckComment(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_TOO_MANY_BALLS_CC:
        return PlayTooManyBallsCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE:
        return PlayTooManyOfPitchType(trigger, category, play);
    case SPEECH_CONSTRAINT_DYNASTY_MODE_ACTIVE:
        return DynastyModeActive(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_BEAN_ALMOST_CC:
        return PlayBeanAlmostCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_BUNT_PRE_CC_1:
        return PlayBuntPreCc1(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_BUNT_PRE_CC_2:
        return PlayBuntPreCc2(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_LEFT_FIELDER_ARM_POWER:
        return PlayLeftFielderArmPower(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_CENTER_FIELDER_ARM_POWER:
        return PlayCenterFielderArmPower(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_RIGHT_FIELDER_ARM_POWER:
        return PlayRightFielderArmPower(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_BATTER_STATS_WIDGET:
        return PlayBatterStatsWidget(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_BATTER_HOT_AND_COLD_ZONES_WIDGET:
        return PlayBatterHotAndColdZonesWidget(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_PITCHER_STATS_AND_ATTRIBUTES_WIDGET:
        return PlayPitcherStatsAndAttributesWidget(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_PITCHER_INDIVIDUAL_PITCHES_WIDGET:
        return PlayPitcherIndividualPitchesWidget(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE_POST_BALL:
        return PlayTooManyOfPitchTypePostBall(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_TOO_MANY_OF_PITCH_TYPE_POST_STRIKE:
        return PlayTooManyOfPitchTypePostStrike(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_DOUBLE_PLAY_PRE_CC:
        return PlayDoublePlayPreCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_HIT_AND_RUN_PRE_CC:
        return PlayHitAndRunPreCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_HIT_BEHIND_RUNNER_CC_OFFENCE:
        return PlayHitBehindRunnerCcOffence(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_HIT_BEHIND_RUNNER_CC_DEFENCE:
        return PlayHitBehindRunnerCcDefence(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_STEAL_PRE_CC_BASE_STEALING:
        return PlayStealPreCcBaseStealing(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_STEAL_PRE_CC_OFFENCE:
        return PlayStealPreCcOffence(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_SACFLY_PRE_CC:
        return PlaySacflyPreCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_SCORING_OPPORTUNITY_CC:
        return PlayScoringOpportunityCc(trigger, category, play);
    case SPEECH_CONSTRAINT_CHECKED_SWING:
        return CheckedSwing(trigger, category, play);
    case SPEECH_CONSTRAINT_MISEXECUTED_SWING:
        return MisexecutedSwing(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_RESTART_DURING_PLAY:
        return NoRestartDuringPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_BALL_CONTACTED_BAT:
        return BallContactedBat(trigger, category, play);
    case SPEECH_CONSTRAINT_BALL_PASSED_THROUGH_STRIKE_ZONE:
        return BallPassedThroughStrikeZone(trigger, category, play);
    case SPEECH_CONSTRAINT_MISEXECUTED_PITCH:
        return MisexecutedPitch(trigger, category, play);
    case SPEECH_CONSTRAINT_RUNNER_ON_FIRST:
        return RunnerOnFirst(trigger, category, play);
    case SPEECH_CONSTRAINT_RUNNER_ON_SECOND:
        return RunnerOnSecond(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_PENULTIMATE_INNING:
        return PlayPenultimateInning(trigger, category, play);
    case SPEECH_CONSTRAINT_MAX_OUTS_NOT_REACHED:
        return MaxOutsNotReached(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_STEAL_ATTEMPTS_IN_PLAY:
        return NoStealAttemptsInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_ADVANCES_IN_PLAY:
        return NoAdvancesInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_ATTEMPTED_BUNT:
        return AttemptedBunt(trigger, category, play);
    case SPEECH_CONSTRAINT_FOUL_OCCURRED:
        return FoulOccurred(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_SWUNG_AT_PITCH:
        return BatterSwungAtPitch(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_DID_NOT_SWING_AT_PITCH:
        return BatterDidNotSwingAtPitch(trigger, category, play);
    case SPEECH_CONSTRAINT_THREE_PITCHES_THROWN:
        return ThreePitchesThrown(trigger, category, play);
    case SPEECH_CONSTRAINT_OBVIOUS_BALL:
        return ObviousBall(trigger, category, play);
    case SPEECH_CONSTRAINT_DID_NOT_ATTEMPT_SACRIFICE_BUNT:
        return DidNotAttemptSacrificeBunt(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_STRIKEOUT_MANY_IN_GAME_CC:
        return PlayStrikeoutManyInGameCc(trigger, category, play);
    case SPEECH_CONSTRAINT_PITCH_INTENDED_TO_BE_STRIKE:
        return PitchIntendedToBeStrike(trigger, category, play);
    case SPEECH_CONSTRAINT_PITCH_INTENDED_TO_BE_BALL:
        return PitchIntendedToBeBall(trigger, category, play);
    case SPEECH_CONSTRAINT_ONE_OUT_MADE_IN_PLAY:
        return OneOutMadeInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_OUTS_MADE_IN_PLAY:
        return NoOutsMadeInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_TWO_OUTS_MADE_IN_PLAY:
        return TwoOutsMadeInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_BOBBLED_CATCH:
        return ReplayShowingBobbledCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_BAREHANDED_CATCH:
        return ReplayShowingBarehandedCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_MISSED_CATCH:
        return ReplayShowingMissedCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_TIPPED_CATCH:
        return ReplayShowingTippedCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_ERROR_CATCH:
        return ReplayShowingErrorCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_NO_MISSED_CATCHES:
        return ReplayShowingNoMissedCatches(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_DIVING_OR_SLIDING_CATCH:
        return ReplayShowingDivingOrSlidingCatch(trigger, category, play);
    case SPEECH_CONSTRAINT_GENERAL:
        return General(trigger, category, play);
    case SPEECH_CONSTRAINT_SPECIFIC:
        return Specific(trigger, category, play);
    case SPEECH_CONSTRAINT_REAL_GRASS:
        return RealGrass(trigger, category, play);
    case SPEECH_CONSTRAINT_BALL_DID_NOT_CONTACT_BAT:
        return BallDidNotContactBat(trigger, category, play);
    case SPEECH_CONSTRAINT_LEAD_RUNNER_OUT:
        return LeadRunnerOut(trigger, category, play);
    case SPEECH_CONSTRAINT_ANY_RUNNER_OUT:
        return AnyRunnerOut(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_RUNNERS_ON_BASE:
        return NoRunnersOnBase(trigger, category, play);
    case SPEECH_CONSTRAINT_RUN_SCORES_IN_PLAY:
        return RunScoresInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_IS_OUT:
        return BatterIsOut(trigger, category, play);
    case SPEECH_CONSTRAINT_THIRD_BASE_RUNNER_IS_OUT:
        return ThirdBaseRunnerIsOut(trigger, category, play);
    case SPEECH_CONSTRAINT_BUNT_SUCCESSFUL:
        return BuntSuccessful(trigger, category, play);
    case SPEECH_CONSTRAINT_RUNNERS_ON_BASE:
        return RunnersOnBase(trigger, category, play);
    case SPEECH_CONSTRAINT_GAME_NOT_OVER:
        return GameNotOver(trigger, category, play);
    case SPEECH_CONSTRAINT_NO_HITTER_POSSIBLE:
        return NoHitterPossible(trigger, category, play);
    case SPEECH_CONSTRAINT_GAME_IS_TIED:
        return GameIsTied(trigger, category, play);
    case SPEECH_CONSTRAINT_TOP_OF_INNING:
        return TopOfInning(trigger, category, play);
    case SPEECH_CONSTRAINT_BOTTOM_OF_INNING:
        return BottomOfInning(trigger, category, play);
    case SPEECH_CONSTRAINT_IN_FINAL_INNING:
        return InFinalInning(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_STRUCK_OUT_MORE_THAN_TWICE:
        return BatterStruckOutMoreThanTwice(trigger, category, play);
    case SPEECH_CONSTRAINT_COMEBACKER_HIT_PITCHER_IN_HEAD:
        return ComebackerHitPitcherInHead(trigger, category, play);
    case SPEECH_CONSTRAINT_COMEBACKER_HIT_PITCHER:
        return ComebackerHitPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_PITCHER_FIELDED_HIT_BALL:
        return PitcherFieldedHitBall(trigger, category, play);
    case SPEECH_CONSTRAINT_NON_PITCHER_FIELDED_HIT_BALL:
        return NonPitcherFieldedHitBall(trigger, category, play);
    case SPEECH_CONSTRAINT_AT_LEAST_TWO_BALLS:
        return AtLeastTwoBalls(trigger, category, play);
    case SPEECH_CONSTRAINT_LESS_THAN_TWO_STRIKES:
        return LessThanTwoStrikes(trigger, category, play);
    case SPEECH_CONSTRAINT_THREE_HUNDRED_KS_IN_SEASON:
        return ThreeHundredKsInSeason(trigger, category, play);
    case SPEECH_CONSTRAINT_CC_DID_NOT_JUST_PLAY:
        return CcDidNotJustPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_MORE_SPECIFIC:
        return MoreSpecific(trigger, category, play);
    case SPEECH_CONSTRAINT_IN_BOTTOM_OF_INNING:
        return InBottomOfInning(trigger, category, play);
    case SPEECH_CONSTRAINT_IN_TOP_OF_INNING:
        return InTopOfInning(trigger, category, play);
    case SPEECH_CONSTRAINT_CLOSE_GAME:
        return CloseGame(trigger, category, play);
    case SPEECH_CONSTRAINT_WIDGET_RATING_LESS_IMPORTANT:
        return WidgetRatingLessImportant(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_SHOWING_BLOWN_CALL_BY_UMP:
        return ReplayShowingBlownCallByUmp(trigger, category, play);
    case SPEECH_CONSTRAINT_REPLAY_NOT_SHOWING_BLOWN_CALL_BY_UMP:
        return ReplayNotShowingBlownCallByUmp(trigger, category, play);
    case SPEECH_CONSTRAINT_FIRST_PITCH_OF_GAME:
        return FirstPitchOfGame(trigger, category, play);
    case SPEECH_CONSTRAINT_DYNASTY_MODE_INACTIVE:
        return DynastyModeInactive(trigger, category, play);
    case SPEECH_CONSTRAINT_75_PERCENT:
        return SeventyFivePercent(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_GENERIC_BALL_PBP:
        return PlayGenericBallPbp(trigger, category, play);
    case SPEECH_CONSTRAINT_PREINTENTIONAL_WALK:
        return PreintentionalWalk(trigger, category, play);
    case SPEECH_CONSTRAINT_THREE_TIMES_PER_GAME:
        return ThreeTimesPerGame(trigger, category, play);
    case SPEECH_CONSTRAINT_BALL_DID_NOT_PASS_THROUGH_STRIKE_ZONE:
        return BallDidNotPassThroughStrikeZone(trigger, category, play);
    case SPEECH_CONSTRAINT_SMOKING_JACKET_ACTIVE:
        return SmokingJacketActive(trigger, category, play);
    case SPEECH_CONSTRAINT_SMOKING_JACKET_INACTIVE:
        return SmokingJacketInactive(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_PLAYED_LAST_SEASON:
        return BatterPlayedLastSeason(trigger, category, play);
    case SPEECH_CONSTRAINT_PITCHER_PLAYED_LAST_SEASON:
        return PitcherPlayedLastSeason(trigger, category, play);
    case SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_UPPER_EDGE:
        return LastPitchCloseToUpperEdge(trigger, category, play);
    case SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_LOWER_EDGE:
        return LastPitchCloseToLowerEdge(trigger, category, play);
    case SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_INSIDE_CORNER:
        return LastPitchCloseToInsideCorner(trigger, category, play);
    case SPEECH_CONSTRAINT_LAST_PITCH_CLOSE_TO_OUTSIDE_CORNER:
        return LastPitchCloseToOutsideCorner(trigger, category, play);
    case SPEECH_CONSTRAINT_POOR_BATTER_ONCE_PER_PITCHER_PER_GAME:
        return PoorBatterOncePerPitcherPerGame(trigger, category, play);
    case SPEECH_CONSTRAINT_WALK_WILL_SETUP_FORCE_PLAY:
        return WalkWillSetupForcePlay(trigger, category, play);
    case SPEECH_CONSTRAINT_25_PERCENT:
        return TwentyFivePercent(trigger, category, play);
    case SPEECH_CONSTRAINT_RUNNERS_ADVANCED_IN_PLAY:
        return RunnersAdvancedInPlay(trigger, category, play);
    case SPEECH_CONSTRAINT_FOCUS_ON_BATTER:
        return FocusOnBatter(trigger, category, play);
    case SPEECH_CONSTRAINT_FOCUS_ON_PITCHER:
        return FocusOnPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_STARTING_PITCHER:
        return StartingPitcher(trigger, category, play);
    case SPEECH_CONSTRAINT_CURRENT_SEASON_PITCHER_COMMENT_VALID:
        return CurrentSeasonPitcherCommentValid(trigger, category, play);
    case SPEECH_CONSTRAINT_CURRENT_SEASON_PITCHER_COMMENT_INVALID:
        return CurrentSeasonPitcherCommentInvalid(trigger, category, play);
    case SPEECH_CONSTRAINT_CURRENT_SEASON_BATTER_COMMENT_VALID:
        return CurrentSeasonBatterCommentValid(trigger, category, play);
    case SPEECH_CONSTRAINT_CURRENT_SEASON_BATTER_COMMENT_INVALID:
        return CurrentSeasonBatterCommentInvalid(trigger, category, play);
    case SPEECH_CONSTRAINT_GENERAL_PITCHER_COMMENT_VALID:
        return GeneralPitcherCommentValid(trigger, category, play);
    case SPEECH_CONSTRAINT_MORE_THAN_ONE_INNING_IN_GAME:
        return MoreThanOneInningInGame(trigger, category, play);
    case SPEECH_CONSTRAINT_NOT_HEART_OF_THE_LINEUP:
        return NotHeartOfTheLineup(trigger, category, play);
    case SPEECH_CONSTRAINT_LESS_THAN_TWO_OUTS:
        return LessThanTwoOuts(trigger, category, play);
    case SPEECH_CONSTRAINT_FIRST_PITCH_WAS_STRIKE:
        return FirstPitchWasStrike(trigger, category, play);
    case SPEECH_CONSTRAINT_FIRST_PITCH_WAS_BALL:
        return FirstPitchWasBall(trigger, category, play);
    case SPEECH_CONSTRAINT_AT_LEAST_THREE_STRIKEOUTS_IN_GAME:
        return AtLeastThreeStrikeoutsInGame(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_WORLD_SERIES_PENULTIMATE_INNING:
        return PlayWorldSeriesPenultimateInning(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_COUNT:
        return PlayCount(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_PITCHER_HAS_NO_STUFF:
        return PlayPitcherHasNoStuff(trigger, category, play);
    case SPEECH_CONSTRAINT_PLAY_PITCHER_HAS_HIS_STUFF:
        return PlayPitcherHasHisStuff(trigger, category, play);
    case SPEECH_CONSTRAINT_BATTER_FOOTSPEED:
        return BatterFootspeed(trigger, category, play);
    case SPEECH_CONSTRAINT_WIDGET_RATING_MORE_IMPORTANT:
        return WidgetRatingMoreImportant(trigger, category, play);
    case SPEECH_CONSTRAINT_REGULAR_SEASON:
        return RegularSeason(trigger, category, play);
    }
    return 0.0f;
}

// Marks a condition that must hold. The game does not test it.
#define SPEECH_CHECK(cond) ((void)(cond))

// Chooses a line for this moment and says it. Each line starts with the full score and gets the lowest
// one that the constraints of its categories allow.
bool cSpeechDB::Say(int trigger, PlayState* play)
{
    if (kSpeechTriggerTunings[trigger] != NUM_TUNINGS) {
        const float low = 0.0f;
        const float high = 100.0f;
        float chance = play->mPitcher->mScene->BlendTuningValues(kSpeechTriggerTunings[trigger], low, high);
        float roll = rand() % 100;
        if (roll > chance) {
            return false;
        }
    }
    if (!mEventsAtTriggers.IsLoaded()) {
        return false;
    }

    mpCandidates->Clear();
    const float lowest = 10.0f;
    SpeechRange events = mEventsAtTriggers.mpRanges[trigger];
    for (int i = events.mFirst; i < events.mEnd; i++) {
        SpeechEvent event = mEventsAtTriggers.mpValues[i];
        if (mEventsAtTriggers.mpColumns->IsValid(event)) {
            SpeechCandidate candidate;
            if (GetOpenParameterCount(event) != 0) {
                candidate = RateEvent(event, trigger, play);
            } else {
                candidate.mScore = 100.0f;
                SPEECH_CHECK(GetOpenParameterCount(event) == 0);
                candidate.mRequest.mEvent = event;
            }
            SpeechRange categories = mCategoriesOfEvents.mpRanges[event];
            for (int j = categories.mFirst; j < categories.mEnd; j++) {
                SpeechCategory category = mCategoriesOfEvents.mpValues[j];
                if (mCategoriesOfEvents.mpColumns->IsValid(category)) {
                    if (candidate.mScore < lowest) {
                        break;
                    }
                    SpeechRange constraints = mConstraintsOnCategories.mpRanges[category];
                    for (int k = constraints.mFirst; k < constraints.mEnd; k++) {
                        SpeechConstraint constraint = mConstraintsOnCategories.mpValues[k];
                        if (mConstraintsOnCategories.mpColumns->IsValid(constraint)) {
                            if (candidate.mScore < lowest) {
                                break;
                            }
                            float score = CheckConstraint(trigger, category, constraint, play);
                            if (score < candidate.mScore) {
                                candidate.mScore = score;
                            }
                        }
                    }
                }
            }
            if (candidate.mScore >= lowest) {
                mpCandidates->Insert(candidate);
            }
        }
    }

    SpeechRange virtualEvents = mVirtualEventsAtTriggers.mpRanges[trigger];
    for (int i = virtualEvents.mFirst; i < virtualEvents.mEnd; i++) {
        VirtualSpeechEvent event = mVirtualEventsAtTriggers.mpValues[i];
        if (mVirtualEventsAtTriggers.mpColumns->IsValid(event) && event < NUM_VIRTUAL_SPEECH_EVENTS) {
            SpeechCandidate candidate;
            candidate.mScore = 100.0f;
            SetVirtualEvent(&candidate.mRequest, event);
            SpeechRange categories = mCategoriesOfVirtualEvents.mpRanges[event];
            for (int j = categories.mFirst; j < categories.mEnd; j++) {
                SpeechCategory category = mCategoriesOfVirtualEvents.mpValues[j];
                if (mCategoriesOfVirtualEvents.mpColumns->IsValid(category)) {
                    SpeechRange constraints = mConstraintsOnCategories.mpRanges[category];
                    for (int k = constraints.mFirst; k < constraints.mEnd; k++) {
                        SpeechConstraint constraint = mConstraintsOnCategories.mpValues[k];
                        if (mConstraintsOnCategories.mpColumns->IsValid(constraint)) {
                            float score = CheckConstraint(trigger, category, constraint, play);
                            if (score < candidate.mScore) {
                                candidate.mScore = score;
                            }
                            if (candidate.mScore < lowest) {
                                break;
                            }
                        }
                    }
                    if (candidate.mScore < lowest) {
                        break;
                    }
                }
            }
            if (candidate.mScore >= lowest) {
                mpCandidates->Insert(candidate);
            }
        }
    }

    if (!mpCandidates->IsEmpty()) {
        SpeechCandidate chosen = *mpCandidates->Choose();
        chosen.mRequest.mBatterId = play->mBatter->GetRosterID();
        chosen.mRequest.mPitcherId = play->mPitcher->GetRosterID();
        chosen.mRequest.mBalls = play->mBalls;
        chosen.mRequest.mStrikes = play->mStrikes;
        if (chosen.mRequest.mIsVirtual == 1) {
            SayVirtual(&chosen.mRequest, play);
        } else {
            Say(&chosen.mRequest, play);
        }
        mpRequests->Append(chosen);
    }
    return true;
}

// A comment of a kind that stands for more than one event: picks the event now, and says it.
void cSpeechDB::SayVirtual(SpeechRequest* request, PlayState* play)
{
    switch (request->mVirtualEvent) {
    case VIRTUAL_SPEECH_EVENT_OUTFIELDER_ARM_POWER_RIGHT:
        SayOutfielderArmPowerRight(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_OUTFIELDER_ARM_POWER_CENTER:
        SayOutfielderArmPowerCenter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_OUTFIELDER_ARM_POWER_LEFT:
        SayOutfielderArmPowerLeft(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BUNT_PRE_CC_1:
        SayBuntPreCc1(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BUNT_PRE_CC_2:
        SayBuntPreCc2(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_HIT_BEHIND_RUNNER_CC_OFFENCE:
        SayHitBehindRunnerCcOffence(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_HIT_BEHIND_RUNNER_CC_DEFENCE:
        SayHitBehindRunnerCcDefence(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STEAL_PRE_CC_BASE_STEALING:
        SayStealPreCcBaseStealing(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STEAL_PRE_CC_OFFENCE:
        SayStealPreCcOffence(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_SACFLY_PRE_CC:
        SaySacflyPreCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_HIT_BY_PTCH:
        SayHitByPtch(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BUNT_FOR_HIT_BUNTER_PUTOUT_CC:
        SayBuntForHitBunterPutoutCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BUNT_RUNNER_OUT:
        SayBuntRunnerOut(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BUNT_WITH_PUTOUT:
        SayBuntWithPutout(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_WILD_PITCH:
        SayWildPitch(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTERCURRENTSEASONSTAT:
        SayBatterCurrentSeasonStat(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTERPREVIOUSSEASONSTAT:
        SayBatterPreviousSeasonStat(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_RUN_SCORED_CC:
        SayGeneralRunScoredCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_CATCH_FOR_OUT_CC:
        SayGeneralCatchForOutCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_HOME_PLATE_COLLISION_CC:
        SayHomePlateCollisionCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_SACRIFICE_FLY_CC:
        SayGeneralSacrificeFlyCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_STEALING_CC:
        SayGeneralStealingCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_STRIKEOUT_CC:
        SayGeneralStrikeoutCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCHER_THREE_HUNDRED_STRIKEOUTS_IN_SEASON:
        SayPitcherThreeHundredStrikeoutsInSeason(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_NO_HITTER_POSSIBLE:
        SayNoHitterPossible(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_MISEXECUTED_SWING_INTENT:
        SayMisexecutedSwingIntent(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_HIT_AND_OUTCOME_CC:
        SayGeneralHitAndOutcomeCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_FORCED_OR_TAGGED_OUT_CC:
        SayGeneralForcedOrTaggedOutCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_PICKED_OFF_CC:
        SayGeneralPickedOffCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_ALL_POST_PLAY_CC:
        SayAllPostPlayCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_DOUBLEPLAY_CC:
        SayGeneralDoubleplayCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_HIT_BY_PITCH_CC:
        SayGeneralHitByPitchCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_INFLDR_ERR_CATCH:
        SayInfldrErrCatch(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_PREV_STOLEN_BASES:
        SayBatterPrevStolenBases(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCH_INTRO_LEVEL_1:
        SayPitchIntroLevel1(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCH_INTRO_LTT:
        SayPitchIntroLtt(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_FOOTSPEED:
        SayBatterFootspeed(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_FIELDING_HIT_BALL_CC:
        SayGeneralFieldingHitBallCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_BUNTING_CC:
        SayGeneralBuntingCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKEOUT_FOCUS_ON_BATTER:
        SayStrikeoutFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKEOUT_FOCUS_ON_PITCHER:
        SayStrikeoutFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_ALL_RUNNER_ADVANCING_CC:
        SayAllRunnerAdvancingCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_WALK_CC:
        SayGeneralWalkCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_FOCUS_ON_PITCHER:
        SayStrikeFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_FOCUS_ON_BATTER:
        SayStrikeFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_LTT_FOCUS_ON_PITCHER:
        SayStrikeLttFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_LTT_FOCUS_ON_BATTER:
        SayStrikeLttFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKEOUT_CC_FOCUS_ON_BATTER:
        SayStrikeoutCcFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKEOUT_CC_FOCUS_ON_PITCHER:
        SayStrikeoutCcFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_FOCUS_ON_PITCHER:
        SayBallFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_FOCUS_ON_BATTER:
        SayBallFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_LTT_FOCUS_ON_PITCHER:
        SayBallLttFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_LTT_FOCUS_ON_BATTER:
        SayBallLttFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_CC_FOCUS_ON_BATTER:
        SayBallCcFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BALL_CC_FOCUS_ON_PITCHER:
        SayBallCcFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_CC_FOCUS_ON_BATTER:
        SayStrikeCcFocusOnBatter(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKE_CC_FOCUS_ON_PITCHER:
        SayStrikeCcFocusOnPitcher(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_STRIKEOUT_MISSED_BUNT:
        SayStrikeoutMissedBunt(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_SAFE_IN_REPLAY_CC:
        SayGeneralSafeInReplayCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_RBI_CC:
        SayGeneralRbiCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_RUN_SCORED_IN_REPLAY_CC:
        SayGeneralRunScoredInReplayCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCHER_RATED_PITCH:
        SayPitcherRatedPitch(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCHER_BEST_PITCH:
        SayPitcherBestPitch(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCHER_PITCH_LIST:
        SayPitcherPitchList(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PHASE_ONE_PITCHER_COMMENT:
        SayPhaseOnePitcherComment(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_PITCHERERA:
        SayPitcherEra(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_PREV_AVG_HR_RBI:
        SayBatterPrevAvgHrRbi(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_COUNT:
        SayCount(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_COUNT_LTT:
        SayCountLtt(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_GENERAL_CUTOFF_PLAY_NO_OUT_CC:
        SayGeneralCutoffPlayNoOutCc(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_2B:
        SayBatterCurrent2b(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_3B:
        SayBatterCurrent3b(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_HITS:
        SayBatterCurrentHits(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_RUNS_SCORED:
        SayBatterCurrentRunsScored(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_STOLEN_BASES:
        SayBatterCurrentStolenBases(request, play);
        break;
    case VIRTUAL_SPEECH_EVENT_BATTER_CURRENT_AVG_HR_RBI:
        SayBatterCurrentAvgHrRbi(request, play);
        break;
    }
}

// A replay starts: what it shows decides what may be said over it.
void cSpeechDB::RecordReplay(ReplayReason reason, PlayState* play)
{
    int trigger = NUM_SPEECH_TRIGGERS;
    switch (reason) {
    case REPLAY_BAD_SWING:
        trigger = SPEECH_TRIGGER_DURING_MISEXECUTED_SWING_AR;
        break;
    case REPLAY_CHECKED_SWING:
        trigger = SPEECH_TRIGGER_DURING_CHECK_SWING_CONTACT_AR;
        break;
    case REPLAY_HIT_AND_PLAY:
        trigger = SPEECH_TRIGGER_DURING_BUNT_FOR_BASE_HIT_AR;
        break;
    case REPLAY_HIT:
        trigger = SPEECH_TRIGGER_DURING_HIT_ISOLATION_AR;
        break;
    case REPLAY_RUN_SCORES:
        trigger = SPEECH_TRIGGER_DURING_HIT_ISOLATION_AR;
        break;
    case REPLAY_HOMERUN:
        trigger = SPEECH_TRIGGER_DURING_HOMERUN_WATCHING_BALL_AR;
        break;
    case REPLAY_HOMERUN_BATTER:
        trigger = SPEECH_TRIGGER_DURING_HOMERUN_WATCHING_BATTER_AR;
        break;
    case REPLAY_OUT_AT_1ST:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_FIRST_AR;
        break;
    case REPLAY_OUT_AT_2ND:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_SECOND_AR;
        break;
    case REPLAY_OUT_AT_3RD:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_THIRD_AR;
        break;
    case REPLAY_OUT_AT_HOME:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_OUT_AT_HOME_AR;
        break;
    case REPLAY_SAFE_AT_1ST:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_FIRST_AR;
        break;
    case REPLAY_SAFE_AT_2ND:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_SECOND_AR;
        break;
    case REPLAY_SAFE_AT_3RD:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_THIRD_AR;
        break;
    case REPLAY_SAFE_AT_HOME:
        trigger = SPEECH_TRIGGER_DURING_CLOSE_SAFE_AT_HOME_AR;
        break;
    case REPLAY_SPECTACULAR_CATCH:
        trigger = SPEECH_TRIGGER_DURING_SPECTACULAR_CATCH_AR;
        break;
    case REPLAY_STRIKEOUT:
        trigger = SPEECH_TRIGGER_DURING_GENERIC_STRIKEOUT_AR;
        break;
    case REPLAY_STRIKEOUT_BATTER:
        trigger = SPEECH_TRIGGER_DURING_STRIKEOUT_WATCHING_BATTER_AR;
        break;
    case REPLAY_STRIKEOUT_PITCHER:
        trigger = SPEECH_TRIGGER_DURING_STRIKEOUT_WATCHING_PITCHER_AR;
        break;
    case REPLAY_STRIKE_HIGH_OR_LOW:
        trigger = SPEECH_TRIGGER_DURING_STRIKEOUT_LOOKING_HIGH_LOW_PITCH_AR;
        break;
    case REPLAY_STRIKE_CORNER:
        trigger = SPEECH_TRIGGER_DURING_STRIKEOUT_LOOKING_CORNER_PITCH_AR;
        break;
    case REPLAY_BALL_HIGH_OR_LOW:
        trigger = SPEECH_TRIGGER_DURING_WALK_HIGH_LOW_PITCH_AR;
        break;
    case REPLAY_BALL_CORNER:
        trigger = SPEECH_TRIGGER_DURING_WALK_CORNER_PITCH_AR;
        break;
    case REPLAY_HARD_HIT_CAUGHT:
        trigger = SPEECH_TRIGGER_DURING_PITCHER_CATCHES_COMEBACKER_AR;
        break;
    case REPLAY_HARD_HIT_MISSED:
        trigger = SPEECH_TRIGGER_DURING_PITCHER_MISSES_COMEBACKER_AR;
        break;
    case REPLAY_HITS_PITCHER:
        trigger = SPEECH_TRIGGER_DURING_PITCHER_HIT_BY_COMEBACKER_AR;
        break;
    case REPLAY_PITCHER_GETS_OUT:
        trigger = SPEECH_TRIGGER_DURING_PITCHER_GETS_BATTER_OUT_AR;
        break;
    case REPLAY_FIELDS_BALL:
        trigger = SPEECH_TRIGGER_DURING_INFIELDER_FIELDS_BALL_AR;
        break;
    case REPLAY_CATCH_AND_THROW:
        trigger = SPEECH_TRIGGER_DURING_INFIELDER_FIELDS_BALL_AND_THROWS_AR;
        break;
    case REPLAY_CUTOFF_OUT:
        trigger = SPEECH_TRIGGER_DURING_CUTOFF_MAN_FOR_OUT_AR;
        break;
    case REPLAY_CUTOFF_PLAY:
        trigger = SPEECH_TRIGGER_DURING_CUTOFF_MAN_NO_OUT_AR;
        break;
    case REPLAY_CATCH:
        trigger = SPEECH_TRIGGER_DURING_FIELDER_CATCHING_AR;
        break;
    case REPLAY_SLIDE:
        trigger = SPEECH_TRIGGER_DURING_DOUBLEPLAY_KILLED_BY_SLIDE_AR;
        break;
    case REPLAY_DOUBLE_PLAY:
        trigger = SPEECH_TRIGGER_DURING_STANDARD_DOUBLE_PLAY_AR;
        break;
    case REPLAY_STEALS_2ND:
        trigger = SPEECH_TRIGGER_DURING_STEAL_SECOND_AR;
        break;
    case REPLAY_STEALS_3RD:
        trigger = SPEECH_TRIGGER_DURING_STEAL_THIRD_AR;
        break;
    case REPLAY_STEALS_HOME:
        trigger = SPEECH_TRIGGER_DURING_STEAL_HOME_AR;
        break;
    case REPLAY_HOME_PLATE_COLLISION:
        trigger = SPEECH_TRIGGER_DURING_HOME_PLATE_COLLISION_AR;
        break;
    case REPLAY_HIT_BY_PITCH:
        trigger = SPEECH_TRIGGER_DURING_HIT_BY_PITCH_AR;
        break;
    case REPLAY_WILD_PITCH:
        trigger = SPEECH_TRIGGER_DURING_WILD_PITCH_AR;
        break;
    case REPLAY_SACRIFICE_FLY:
        trigger = SPEECH_TRIGGER_DURING_SACRIFICE_FLY_AR;
        break;
    case REPLAY_FULL_HIT:
        trigger = SPEECH_TRIGGER_DURING_FULL_PLAY_AR;
        break;
    case REPLAY_PARTIAL_HIT:
        trigger = SPEECH_TRIGGER_DURING_FULL_PLAY_AR;
        break;
    case REPLAY_OVER_WALL:
        trigger = SPEECH_TRIGGER_DURING_FULL_PLAY_AR;
        break;
    case REPLAY_THROW_START:
        trigger = SPEECH_TRIGGER_DURING_FIRST_OF_TWO_PART_FULL_PLAY_AR;
        break;
    case REPLAY_THROW_END:
        trigger = SPEECH_TRIGGER_DURING_SECOND_OF_TWO_PART_FULL_PLAY_AR;
        break;
    case REPLAY_CAUGHT_STEALING_2ND:
        trigger = SPEECH_TRIGGER_DURING_CAUGHT_STEALING_SECOND_AR;
        break;
    case REPLAY_CAUGHT_STEALING_3RD:
        trigger = SPEECH_TRIGGER_DURING_CAUGHT_STEALING_THIRD_AR;
        break;
    case REPLAY_CAUGHT_STEALING_HOME:
        trigger = SPEECH_TRIGGER_DURING_CAUGHT_STEALING_HOME_AR;
        break;
    }
    if (trigger != NUM_SPEECH_TRIGGERS) {
        Say(trigger, play);
    }
}
