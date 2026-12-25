// Builds the lists of scripts to play one after another.
#include "scriptrequest.h"

#include "common/clamp.h"

#include <stdio.h>
#include <string.h>

// How many events each script needs.
extern const int gScriptEventCounts[SCRIPT_COUNT] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 0
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 20
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 40
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 60
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, // 80
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 2, 2, 0, 0, // 100
    0, 0, 0, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 0, 0, 0, 0, 0, 0, 1, // 120
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 2, 0, 2, 0, 2, 1, // 140
    1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, // 160
};

// How many variants each script comes in.
extern const int gScriptVariantCounts[SCRIPT_COUNT] = {
    15, 1, 1, 1, 1, 3, 1, 2, 4, 4, 3, 3, 2, 2, 10, 3, 1, 1, 1, 1, // 0
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 20
    1, 1, 4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, // 40
    1, 1, 4, 1, 2, 1, 1, 1, 1, 1, 1, 1, 5, 2, 8, 1, 1, 1, 1, 1, // 60
    1, 1, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 3, 1, 1, 6, // 80
    6, 6, 1, 1, 1, 1, 1, 10, 2, 2, 2, 4, 4, 6, 4, 6, 1, 1, 6, 1, // 100
    1, 1, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, // 120
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 3, 1, 1, 5, 1, 4, 1, 4, 1, // 140
    1, 2, 1, 1, 10, 2, 2, 2, 3, 1, 3, 3, 5, 1, // 160
};

// The name of each script, without the number of its variant.
const char* gScriptNames[SCRIPT_COUNT] = {
    "Pan", // 0
    "bullpen_away_1_pitcher",
    "bullpen_away_2_pitcher",
    "bullpen_home_1_pitcher",
    "bullpen_home_2_pitcher",
    "homerun_fireworks",
    "eog_fireworks",
    "eog_ws_fireworks",
    "eog_dugout_upset_int1",
    "eog_dugout_happy_int1",
    "eog_dugout_upset_int2", // 10
    "eog_dugout_happy_int2",
    "eog_dugout_upset_int3",
    "eog_dugout_happy_int3",
    "dugout_manager",
    "on_deck_batter",
    "mgr_argument_walkup_first",
    "mgr_argument_walkup_third",
    "mgr_argument_int1",
    "mgr_argument_int1_first",
    "mgr_argument_int1_second", // 20
    "mgr_argument_int1_third",
    "mgr_argument_int1e",
    "mgr_argument_int1e_first",
    "mgr_argument_int1e_second",
    "mgr_argument_int1e_third",
    "mgr_argument_int2",
    "mgr_argument_int2_first",
    "mgr_argument_int2_second",
    "mgr_argument_int2_third",
    "mgr_argument_int2e", // 30
    "mgr_argument_int2e_first",
    "mgr_argument_int2e_second",
    "mgr_argument_int2e_third",
    "mgr_argument_int3",
    "mgr_argument_int3_first",
    "mgr_argument_int3_second",
    "mgr_argument_int3_third",
    "mgr_argument_int3e",
    "mgr_argument_int3e_first",
    "mgr_argument_int3e_second", // 40
    "mgr_argument_int3e_third",
    "eog_firstbase_happy_int1",
    "eog_firstbase_upset_int1",
    "eog_thirdbase_happy_int1",
    "eog_thirdbase_upset_int1",
    "eog_firstbase_happy_int2",
    "eog_firstbase_upset_int2",
    "eog_thirdbase_happy_int2",
    "eog_thirdbase_upset_int2",
    "eog_firstbase_happy_int3", // 50
    "eog_firstbase_upset_int3",
    "eog_thirdbase_happy_int3",
    "eog_thirdbase_upset_int3",
    "eog_pitcher_happy01",
    "eog_pitcher_happy02",
    "eog_pitcher_happy03",
    "eog_pitcher_upset01",
    "eog_pitcher_upset02",
    "eog_pitcher_upset03",
    "eog_ws_pitcher_happy", // 60
    "eog_ws_pitcher_upset",
    "eog_ws_field_happy",
    "eog_ws_field_upset",
    "eog_ws_bat_happy",
    "eog_ws_bat_happy_first",
    "eog_ws_bat_happy_third",
    "homerun_venu_level1",
    "homerun_venu_level2",
    "homerun_venu_level3",
    "homerun_venu_level4", // 70
    "homerun_venu_level5",
    "start_game_players",
    "startinning_bot1st_players",
    "batterintro",
    "batterintro_practice",
    "homerun_sosa_plate_cross",
    "homerun_guerrero_plate_cross",
    "homerun_ramirez_plate_cross",
    "homerun_ortiz_plate_cross",
    "homerun_pujols_plate_cross", // 80
    "homerun_redsox_plate_cross",
    "homerun_generic_plate_cross",
    "homerun_walkoff_level1",
    "homerun_walkoff_level2",
    "check_swing_first_checked",
    "check_swing_first_swung",
    "check_swing_first_strikeout",
    "check_swing_third_checked",
    "check_swing_third_swung",
    "check_swing_third_strikeout", // 90
    "moundvisit_no_reaction",
    "moundvisit_pos_reaction",
    "moundvisit_neg_reaction",
    "endinning_pan",
    "endinning_of_close",
    "hbp_pitcher_eject",
    "hbp_ump_warns_teams",
    "hbp_charge_mound",
    "pinch_runner_first",
    "pinch_runner_second", // 100
    "pinch_runner_third",
    "pitchersub_pitcher_to_mound",
    "pitchersub_mgr_first_left",
    "pitchersub_mgr_first_right",
    "pitchersub_mgr_third_left",
    "pitchersub_mgr_third_right",
    "jumbotron_camera_loop",
    "minimode_happy_batter",
    "minimode_upset_batter",
    "minimode_pitcher_intro", // 110
    "ar_hit_by_pitch",
    "ar_full_play_hit_left",
    "ar_full_play_hit_right",
    "ar_partial_play_hit_left",
    "ar_partial_play_hit_right",
    "ar_catch_and_throw_left",
    "ar_catch_and_throw_right",
    "ar_hit_iso",
    "ar_ground_batter_left_cam",
    "ar_ground_batter_right_cam", // 120
    "ar_home_plate_collision",
    "ar_wild_pitch",
    "ar_double_play",
    "ar_end_ab_corner",
    "ar_end_ab_high_or_low_left",
    "ar_end_ab_high_or_low_right",
    "ar_hit_to_infield_left",
    "ar_hit_to_infield_centre",
    "ar_hit_to_infield_right",
    "ar_field_throw_in_left", // 130
    "ar_field_throw_in_centre",
    "ar_field_throw_in_right",
    "ar_1b_fields_ball",
    "ar_2b_fields_ball",
    "ar_3b_fields_ball",
    "ar_lf_fields_ball",
    "ar_cf_fields_ball",
    "ar_rf_fields_ball",
    "ar_pitcher_fields_ball",
    "ar_ss_fields_ball", // 140
    "ar_1b_catches_ball",
    "ar_2b_catches_ball",
    "ar_3b_catches_ball",
    "ar_lf_catches_ball",
    "ar_cf_catches_ball",
    "ar_rf_catches_ball",
    "ar_pitcher_catches_ball",
    "ar_ss_catches_ball",
    "ar_catcher_catches_ball",
    "ar_ball_hit_over_wall_left", // 150
    "ar_ball_hit_over_wall_right",
    "ar_homerun_batter",
    "ar_p_gets_batter_out",
    "ar_advance_1st_to_2nd",
    "ar_advance_1st_to_3rd",
    "ar_advance_2nd_to_3rd",
    "ar_advance_2nd_to_home",
    "ar_advance_3rd_to_home",
    "ar_advance_home_to_1st",
    "ar_arrive_at_1st", // 160
    "ar_arrive_at_2nd",
    "ar_arrive_at_3rd",
    "ar_arrive_at_home",
    "ar_strikeout",
    "ar_strikeout_batter_left",
    "ar_strikeout_batter_right",
    "ar_strikeout_pitcher",
    "ar_outfielder_brief_spot",
    "ar_debug_freeze_at_event",
    "ar_steal_home", // 170
    "ar_steal_third",
    "ar_steal_second",
    "debug_head_viewer",
};

// Whether each script has resources of its own to load.
extern const int gScriptHasResources[SCRIPT_COUNT] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 0
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 20
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 40
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, // 60
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 80
    1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 100
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 120
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 140
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, // 160
};

// Writes the name of one variant of a script. The camera pans have a number but no name.
void FormatScriptName(char* name, ScriptId scriptId, int variant)
{
    scriptId = CLAMP(scriptId, SCRIPT_PAN, SCRIPT_DEBUG_HEAD_VIEWER);
    variant = CLAMP(variant, 1, GetScriptVariantCount(scriptId));
    if (scriptId == SCRIPT_PAN)
        sprintf(name, "Pan%02d", variant);
    else
        sprintf(name, "%s_%02d", gScriptNames[scriptId], variant);
}

// Fills the first free entry. A full list leaves the request out.
void cScriptRequestList::Add(const char* name, ScriptId scriptId, int unk8, int loadResources,
                             int reason, int team, ScriptDispatchArguments arguments,
                             int keepArguments)
{
    for (int i = 0; i < 8; ++i) {
        if (strlen(mRequests[i].mName) == 0) {
            strcpy(mRequests[i].mName, name);
            mRequests[i].mScriptId = scriptId;
            mRequests[i].mLoadResources = loadResources;
            mRequests[i].mKeepArguments = keepArguments;
            mRequests[i].mDetails = ScriptRequestDetails(reason, team, unk8, arguments);
            break;
        }
    }
}

// Adds a script that is not in the name table.
void cScriptRequestList::Add(const char* name, int unk8, int loadResources, int reason,
                             int team, ScriptDispatchArguments arguments, int keepArguments)
{
    Add(name, SCRIPT_COUNT, unk8, loadResources, reason, team, arguments, keepArguments);
}

// Adds a script from the name table, unless it needs more events than were given.
void cScriptRequestList::AddById(ScriptId scriptId, int variant, int unk8, int reason, int team,
                                 ScriptDispatchArguments arguments, int keepArguments)
{
    int needed = gScriptEventCounts[scriptId];
    int found = 0;
    while (found < 3 && arguments.mEvents[found].IsSet())
        ++found;
    if (found >= needed) {
        scriptId = CLAMP(scriptId, SCRIPT_PAN, SCRIPT_DEBUG_HEAD_VIEWER);
        char name[72];
        FormatScriptName(name, scriptId, variant);
        Add(name, scriptId, unk8, gScriptHasResources[scriptId], reason, team, arguments, keepArguments);
    }
}

// Finds whether any entry holds a script with one of the reasons 42 to 90.
bool cScriptRequestList::Unk80169DC4()
{
    for (int i = 0; i < 8; ++i) {
        if (strlen(mRequests[i].mName) != 0) {
            if (mRequests[i].mDetails.mReason >= 42 && mRequests[i].mDetails.mReason <= 90)
                return true;
        }
    }
    return false;
}
