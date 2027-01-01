// What each kind of comment that stands for more than one event comes to: cSpeechDB::SayVirtual picks one of
// these when the time has come. The kinds have EA's names, from gVirtualSpeechEventNames. LTT is EA's, for the
// short lines. The file's name is ours.
#include "common/audio/speechdb.h"

#include <stdlib.h>

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databasecolumns.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "common/script/scriptcommandcontext.h"
#include "common/audio/commentary.h"
#include "common/audio/speechevents.h"
#include "common/audio/speechparms.h"
#include "common/audio/speechstate.h"

// The statistics that a player can be among the best of the league in.
enum
{
    NUM_RANKED_CATEGORIES = 8
};

// A random number from 0 up to, but not including, count.
#define RANDOM_BELOW(count) ((count) > 0 ? rand() % (count) : 0)

// How strong the arm of an outfielder is.
void cSpeechDB::SayOutfielderArmPowerCenter(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_outfielder_arm_power;
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_CENTER_FIELD);
    Speech_outfielder_arm_power(0x80, SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH)));
}

// The same for the left fielder.
void cSpeechDB::SayOutfielderArmPowerLeft(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_outfielder_arm_power;
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_LEFT_FIELD);
    Speech_outfielder_arm_power(0x100, SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH)));
}

// And for the right fielder.
void cSpeechDB::SayOutfielderArmPowerRight(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_outfielder_arm_power;
    cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, POSITION_RIGHT_FIELD);
    Speech_outfielder_arm_power(0x40, SpeedToMask(fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH)));
}

// The batter might bunt for a hit: how fast they are and the side they bat from.
void cSpeechDB::SayBuntPreCc1(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_bunt_pre_cc;
    float speed = play->mBatter->GetNormalized(PLAYERATTRIB_SPEED);
    cInGameTeam* team = gGameStore->mGames[0]->GetTeam(play->mBatter->mInt708);
    int hand = team->GetBattingHand(team->GetRosterIndex(play->mBatter->GetRosterID()));
    Speech_bunt_pre_cc(4, BatterSpeedToMask(speed), BatsToMask(hand), 0, play->GetGameThirdMask(), play->GetRunnersMask());
}

// They might bunt a runner over.
void cSpeechDB::SayBuntPreCc2(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_bunt_pre_cc;
    Speech_bunt_pre_cc(1, 0, 0, 0, play->GetGameThirdMask(), play->GetRunnersMask());
}

// What the fielders do about a hit behind the runner.
void cSpeechDB::SayHitBehindRunnerCcDefence(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_hit_behind_runner_cc;
    Speech_hit_behind_runner_cc(2, 2, play->GetOutsMask());
}

// The batter tries to hit behind the runner.
void cSpeechDB::SayHitBehindRunnerCcOffence(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_hit_behind_runner_cc;
    Speech_hit_behind_runner_cc(2, 1, play->GetOutsMask());
}

// A runner may be about to steal.
void cSpeechDB::SayStealPreCcBaseStealing(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_steal_pre_cc;
    Speech_steal_pre_cc(1, CaseToMask(play->IsLowStarPower(play->mPitcher->Get(PLAYERATTRIB_STARPOWER))), 0);
}

// The same, seen from the side at bat.
void cSpeechDB::SayStealPreCcOffence(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_steal_pre_cc;
    Speech_steal_pre_cc(0, CaseToMask(play->IsLowStarPower(play->mPitcher->Get(PLAYERATTRIB_STARPOWER))), 1);
}

// A sacrifice fly would score a run. It looks for an outfielder with a strong arm, from right to left field.
void cSpeechDB::SaySacflyPreCc(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_sacfly_pre_cc;
    int isStrong = 0;
    int position;
    for (position = POSITION_RIGHT_FIELD; position >= POSITION_LEFT_FIELD; position--) {
        cPlayer* fielder = play->mPitcher->mScene->GetLineupPlayer(play->mBattingSide == TEAM_HOME, position);
        if (fielder->GetNormalized(PLAYERATTRIB_THROWSTRENGTH) >= 0.75f) {
            isStrong = 1;
            break;
        }
    }
    if (isStrong != 1) {
        position = -1;
    }
    Speech_sacfly_pre_cc(PositionToMask(position), isStrong);
}

// Nothing is said.
void cSpeechDB::SayHitByPtch(SpeechRequest* request, PlayState* play)
{
}

// The batter is put out on a bunt: how the first fielder who had the ball played it, and who that is.
void cSpeechDB::SayBuntWithPutout(SpeechRequest* request, PlayState* play)
{
    cPlayer* fielder = mpCommentary->GetCatcher(0);
    Speech_bunt_with_putout(play->GetFieldingMask(fielder), play->GetPositionMask(fielder));
}

// They bunted for a hit and are out.
void cSpeechDB::SayBuntForHitBunterPutoutCc(SpeechRequest* request, PlayState* play)
{
    cPlayer* fielder = mpCommentary->GetCatcher(0);
    Speech_bunt_for_hit_bunter_putout_cc(BuntToMask(play), play->GetPositionMask(fielder));
}

// A runner is out on a bunt.
void cSpeechDB::SayBuntRunnerOut(SpeechRequest* request, PlayState* play)
{
    Speech_bunt_rnnr_out(play->GetPositionMask(mpCommentary->GetCatcher(0)));
}

// Up to three numbers of this season that put the player among the best ten of the league. Only the
// best places count: the first, else the first five, else all ten; -1 stands for no place. The line is the
// batter's, but it is the pitcher who is looked up.
void cSpeechDB::SayBatterCurrentSeasonStat(SpeechRequest* request, PlayState* play)
{
    cPlayer* pitcher = play->mPitcher;
    cInGameTeam* team = gGameStore->mGames[0]->GetTeam(pitcher->mInt708);
    int categories[NUM_RANKED_CATEGORIES];
    int count = 0;
    int rank = 0;
    int index = team->FindRosterIndex(pitcher->GetRosterID(), 1);
    int i;
    for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
        if (team->GetBattingRank(index, i, 1) == 0) {
            rank = 1;
            categories[count++] = i;
        }
    }
    if (count == 0) {
        for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
            signed char place = team->GetBattingRank(index, i, 1);
            if (place >= 0 && place <= 4) {
                rank = 2;
                categories[count++] = i;
            }
        }
    }
    if (count == 0) {
        for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
            signed char place = team->GetBattingRank(index, i, 1);
            if (place >= 0 && place <= 9) {
                rank = 4;
                categories[count++] = i;
            }
        }
    }
    if (count > 0) {
        // With fewer than three to pick from, a pick stays -1, and the game reads in front of the list.
        int picks[3] = { -1, -1, -1 };
        int picked = 0;
        while (picked < count) {
            int pick = RANDOM_BELOW(count);
            bool isNew = true;
            for (i = 0; i < picked; i++) {
                if (picks[i] == pick) {
                    isNew = false;
                    break;
                }
            }
            if (isNew) {
                picks[i] = pick;
                picked++;
            }
            if (picked > 2) {
                break;
            }
        }
        Speech_batterCurrentSeasonStat(SeasonStatToMask(categories[picks[0]]), rank, 1, SeasonStatToMask(categories[picks[1]]),
           SeasonStatToMask(categories[picks[2]]));
    }
}

// The same from the other set of places.
void cSpeechDB::SayBatterPreviousSeasonStat(SpeechRequest* request, PlayState* play)
{
    cPlayer* pitcher = play->mPitcher;
    cInGameTeam* team = gGameStore->mGames[0]->GetTeam(pitcher->mInt708);
    int categories[NUM_RANKED_CATEGORIES];
    int count = 0;
    int rank = 0;
    int index = team->FindRosterIndex(pitcher->GetRosterID(), 1);
    int i;
    for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
        if (team->GetBattingRank(index, i, 0) == 0) {
            rank = 1;
            categories[count++] = i;
        }
    }
    if (count == 0) {
        for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
            signed char place = team->GetBattingRank(index, i, 0);
            if (place >= 0 && place <= 4) {
                rank = 2;
                categories[count++] = i;
            }
        }
    }
    if (count == 0) {
        for (i = 0; i < NUM_RANKED_CATEGORIES; i++) {
            signed char place = team->GetBattingRank(index, i, 0);
            if (place >= 0 && place <= 9) {
                rank = 4;
                categories[count++] = i;
            }
        }
    }
    if (count > 0) {
        // With fewer than three to pick from, a pick stays -1, and the game reads in front of the list.
        int picks[3] = { -1, -1, -1 };
        int picked = 0;
        while (picked < count) {
            int pick = RANDOM_BELOW(count);
            bool isNew = true;
            for (i = 0; i < picked; i++) {
                if (picks[i] == pick) {
                    isNew = false;
                    break;
                }
            }
            if (isNew) {
                picks[i] = pick;
                picked++;
            }
            if (picked > 2) {
                break;
            }
        }
        Speech_batterPreviousSeasonStat(SeasonStatToMask(categories[picks[0]]), rank, 1, SeasonStatToMask(categories[picks[1]]),
           SeasonStatToMask(categories[picks[2]]));
    }
}

// Nothing is said.
void cSpeechDB::SayWildPitch(SpeechRequest* request, PlayState* play)
{
}

// A run that scored.
void cSpeechDB::SayGeneralRunScoredCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_RUN_SCORED, play, -1);
}

// A caught ball that made an out.
void cSpeechDB::SayGeneralCatchForOutCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_FLY_OUT, play, -1);
}

// A runner who was forced or tagged out, or caught stealing.
void cSpeechDB::SayGeneralForcedOrTaggedOutCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_FORCE_OUT, play, -1);
    mpCommentary->SayRecap(SITUATION_TAGGED_OUT, play, -1);
    mpCommentary->SayRecap(SITUATION_STEAL_ATTEMPT, play, -1);
}

// A collision at home plate.
void cSpeechDB::SayHomePlateCollisionCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_COLLISION, play, -1);
}

// A fly ball that brought a run in.
void cSpeechDB::SayGeneralSacrificeFlyCc(SpeechRequest* request, PlayState* play)
{
    SayGeneralCatchForOutCc(request, play);
    SayGeneralRunScoredCc(request, play);
}

// A steal, whichever way it ended.
void cSpeechDB::SayGeneralStealingCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_STEAL_ATTEMPT, play, -1);
    mpCommentary->SayRecap(SITUATION_TAGGED_OUT, play, -1);
    mpCommentary->SayRecap(SITUATION_STOLEN_BASE, play, -1);
}

// A strikeout.
void cSpeechDB::SayGeneralStrikeoutCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_STRIKEOUT, play, -1);
}

// The pitcher reached three hundred strikeouts in the season.
void cSpeechDB::SayPitcherThreeHundredStrikeoutsInSeason(SpeechRequest* request, PlayState* play)
{
    Speech_strikeouts_in_season_pitcher_cc(1);
}

// The pitcher has not given up a hit so far.
void cSpeechDB::SayNoHitterPossible(SpeechRequest* request, PlayState* play)
{
    Speech_no_hitter_possible(play->GetInningBit(), play->GetPitcherName(), play->GetInningStateMask());
    Speech_no_hitter_possible_cc();
}

// Nothing is said.
void cSpeechDB::SayMisexecutedSwingIntent(SpeechRequest* request, PlayState* play)
{
}

// A hit and what became of it.
void cSpeechDB::SayGeneralHitAndOutcomeCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_HIT, play, -1);
    mpCommentary->SayRecap(SITUATION_SINGLE, play, -1);
    mpCommentary->SayRecap(SITUATION_DOUBLE, play, -1);
    mpCommentary->SayRecap(SITUATION_TRIPLE, play, -1);
    mpCommentary->SayRecap(SITUATION_GROUND_RULE_DOUBLE, play, -1);
    mpCommentary->SayRecap(SITUATION_INFIELD_FLY, play, -1);
    mpCommentary->SayRecap(SITUATION_INSIDE_PARK_HOME_RUN, play, -1);
}

// A double play, or the slide that broke it up.
void cSpeechDB::SayGeneralDoubleplayCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_FORCE_OUT, play, -1);
    mpCommentary->SayRecap(SITUATION_BREAK_UP_SLIDE, play, -1);
}

// A batter who was hit by the pitch.
void cSpeechDB::SayGeneralHitByPitchCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_HIT_BY_PITCH, play, -1);
}

// Nothing is said.
void cSpeechDB::SayInfldrErrCatch(SpeechRequest* request, PlayState* play)
{
}

// Nothing is said.
void cSpeechDB::SayBatterPrevStolenBases(SpeechRequest* request, PlayState* play)
{
}

// The batter's average, runs batted in and home runs: last season's in a franchise, else this season's.
void cSpeechDB::SayBatterPrevAvgHrRbi(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_previous_avg_hr_rbi;
    cPlayer* batter = play->mBatter;
    int average;
    int homeRuns;
    int runsBattedIn;
    if (cFESettings::Get()->IsFranchise()) {
        average = (int)((batter->GetBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS, STATS_LAST_SEASON) + 0.0005f) * 1000.0f);
        homeRuns = batter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS, STATS_LAST_SEASON);
        runsBattedIn = batter->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, ALL_STAT_SPLITS, STATS_LAST_SEASON);
    } else {
        average = (int)((batter->GetBattingSplitAverage(BATTING_AVERAGE, ALL_STAT_SPLITS, STATS_SEASON) + 0.0005f) * 1000.0f);
        runsBattedIn = batter->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, ALL_STAT_SPLITS, STATS_SEASON);
        homeRuns = batter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS, STATS_SEASON);
    }
    Speech_batter_previous_avg_hr_rbi(0x260, average - 200, runsBattedIn, homeRuns);
}

// The next pitch, with the count, the pitcher's name and the kind of pitch. Early in an at-bat, unless the
// inning just began, the runners and outs come after it.
void cSpeechDB::SayPitchIntroLevel1(SpeechRequest* request, PlayState* play)
{
    Speech_pitch_intro_level_1(1, play->GetCountBit(), play->GetPitcherName(), play->GetCountMask(),
                               play->GetPitchTypeMask());
    if (play->mInningBatters[play->mPitcher->mInt708][0] > 1
        && (play->mUnk278 == 0 || play->mUnk278 == 1 && play->mPitches[0].mUnk4)) {
        Speech_bases_and_outs(play->GetRunnersMask(), play->GetOutsMask());
    }
}

// The same in fewer words.
void cSpeechDB::SayPitchIntroLtt(SpeechRequest* request, PlayState* play)
{
    Speech_pitch_intro_LTT(play->GetCountMask(), play->GetCountBit(), 1, play->GetPitchTypeMask(),
                           play->GetOutsMask());
    if (play->mInningBatters[play->mPitcher->mInt708][0] > 1
        && (play->mUnk278 == 0 || play->mUnk278 == 1 && play->mPitches[0].mUnk4)) {
        Speech_bases_and_outs(play->GetRunnersMask(), play->GetOutsMask());
    }
}

// How fast the batter runs.
void cSpeechDB::SayBatterFootspeed(SpeechRequest* request, PlayState* play)
{
    Speech_batter_footspeed(play->GetSpeedMask());
    Speech_batter_footspeed_cc(play->GetSpeedMask());
}

// A ball that a fielder misplayed, tipped or missed.
void cSpeechDB::SayGeneralFieldingHitBallCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_ERROR, play, -1);
    mpCommentary->SayRecap(SITUATION_TIPPED_BALL, play, -1);
    mpCommentary->SayRecap(SITUATION_MISSED_BALL, play, -1);
}

// A bunt.
void cSpeechDB::SayGeneralBuntingCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayAfterBunt(play);
}

// A runner who was picked off.
void cSpeechDB::SayGeneralPickedOffCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_PICKED_OFF, play, -1);
}

// The play that just ended.
void cSpeechDB::SayAllPostPlayCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->RecapPlay(mpCommentary->GetPlayEnd(), play);
}

// A strikeout, as the pitcher's doing.
void cSpeechDB::SayStrikeoutFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_strikeout_level_1_pitcher(play->GetCheckedSwingMask(), play->GetGameThirdMask(),
                                     play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetPitcherNameNumber(),
                                     play->GetPitchZoneMask(), play->GetInningStateMask());
    Speech_strikeout_level_1(play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetCheckedSwingMask(),
                             play->GetPitchZoneMask());
}

// A strikeout, as the batter's fault.
void cSpeechDB::SayStrikeoutFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_strikeout_level_1_batter(play->GetCheckedSwingMask(), play->GetInningStateMask(),
                                    play->GetBatterNameNumber(), play->GetPitchTypeMask(), play->GetPitchZoneMask());
    Speech_strikeout_level_1(play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetCheckedSwingMask(),
                             play->GetPitchZoneMask());
}

// Runners who took another base.
void cSpeechDB::SayAllRunnerAdvancingCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayExtraBase(mpCommentary->GetPlayEnd(), play);
}

// A walk, meant or not.
void cSpeechDB::SayGeneralWalkCc(SpeechRequest* request, PlayState* play)
{
    mpCommentary->SayRecap(SITUATION_WALK, play, -1);
    mpCommentary->SayRecap(SITUATION_INTENTIONAL_WALK, play, -1);
}

// A strike, as the pitcher's doing.
void cSpeechDB::SayStrikeFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_strike_level_1_pitcher(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                                  play->GetPitchZoneMask(), play->GetAimMask(), play->GetPitchTypeMask(),
                                  play->GetPitcherNameNumber(), play->GetPitchSpeedMask());
    Speech_strike_level_1(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetPitchTypeMask(),
                          play->GetPitchZoneMask(), play->GetPitchSpeedMask(), play->GetCountBit(),
                          play->GetCountMask());
}

// A strike, seen from the batter.
void cSpeechDB::SayStrikeFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_strike_level_1_batter(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                                 play->GetPitchSpeedMask(), play->GetPitchTypeMask(), play->GetAimMask(),
                                 play->GetPitchLocationMask(), play->GetPitchZoneMask(), play->GetSwingTimingMask(),
                                 play->GetBatterNameNumber());
    Speech_strike_level_1(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetPitchTypeMask(),
                          play->GetPitchZoneMask(), play->GetPitchSpeedMask(), play->GetCountBit(),
                          play->GetCountMask());
}

// The same two in fewer words.
void cSpeechDB::SayStrikeLttFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_strike_LTT_pitcher(play->GetPitchZoneMask(), play->GetPitchTypeMask(), play->GetCheckedSwingMask(),
                              play->GetCountBit(), play->GetCountMask());
    Speech_strike_LTT(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                      play->GetPitchTypeMask(), play->GetPitchZoneMask(), play->GetPitchQualityMask(),
                      play->GetAimMask(), play->GetPitchLocationMask());
}

// The short one about the batter.
void cSpeechDB::SayStrikeLttFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_strike_LTT_batter(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                             play->GetPitchTypeMask());
    Speech_strike_LTT(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                      play->GetPitchTypeMask(), play->GetPitchZoneMask(), play->GetPitchQualityMask(),
                      play->GetAimMask(), play->GetPitchLocationMask());
}

// More about a strikeout, seen from the batter. In a franchise game it can be about a round number of
// strikeouts, once the batter has played five games.
void cSpeechDB::SayStrikeoutCcFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    int milestone = 0;
    if (cFESettings::Get()->IsFranchise() && play->mPitcher->mScene->mBackend->mConditions->mUnk1C == 2) {
        cFESeries series = cFESettings::Get()->mSeries;
        if (series.mRound == -1 && play->mBatter->GetSeasonBattingStat(BATTING_GAMES) > 4) {
            milestone = play->GetBatterStrikeoutMilestoneMask();
        }
    }
    Speech_strkeout_cc_batter(play->GetPitchLocationMask(), play->GetCheckedSwingMask(),
                              play->GetBatterStrikeoutsMask(), play->GetPitchTypeMask(), play->GetGameThirdMask(),
                              play->GetAimMask(), play->GetLeadMask(), milestone);
    Speech_strikeout_cc(play->GetGameThirdMask(), play->GetCheckedSwingMask(), play->GetAimMask(),
                        play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetPitcherStrikeoutsMask());
}

// More about a strikeout, as the pitcher's doing.
void cSpeechDB::SayStrikeoutCcFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_strikeout_cc_pitcher(play->GetCheckedSwingMask(), play->GetAimMask(), play->GetGameThirdMask(),
                                play->GetPitchTypeMask(), play->GetAccuracyMask(),
                                play->GetPitchQualityMask(), play->GetLeadMask(),
                                play->GetPitcherStrikeoutsMask(), play->GetPitchLocationMask(),
                                play->GetRepeatedPitchMask());
    Speech_strikeout_cc(play->GetGameThirdMask(), play->GetCheckedSwingMask(), play->GetAimMask(),
                        play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetPitcherStrikeoutsMask());
}

// A ball, seen from the pitcher.
void cSpeechDB::SayBallFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_ball_level_1_pitcher(play->GetCheckedSwingMask(), play->GetAccuracyMask(),
                                play->GetPitchLocationMask(), play->GetPitchTypeMask(),
                                play->GetRepeatedPitchMask(), play->GetPitchSpeedMask(), play->GetPitcherNameNumber(),
                                play->GetCountBit(), play->GetCountMask());
    Speech_ball_level_1(play->GetPitchLocationMask(), play->GetPitchTypeMask(), play->GetAimMask(),
                        play->GetCheckedSwingMask(), play->GetAccuracyMask(), play->GetPitchSpeedMask(),
                        play->GetRepeatedPitchMask());
}

// A ball, seen from the batter.
void cSpeechDB::SayBallFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_ball_level_1_batter(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetPitchLocationMask(),
                               play->GetCountMask(), play->GetBatterNameNumber(),
                               play->GetUnusedBatterMask(), play->GetPitchTypeMask(),
                               play->GetAccuracyMask(), play->GetAimMask());
    Speech_ball_level_1(play->GetPitchLocationMask(), play->GetPitchTypeMask(), play->GetAimMask(),
                        play->GetCheckedSwingMask(), play->GetAccuracyMask(), play->GetPitchSpeedMask(),
                        play->GetUnusedBatterMask());
}

// The short one about the batter.
void cSpeechDB::SayBallLttFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_ball_LTT_batter(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetCountMask(),
                           play->GetPitchTypeMask(), play->GetCountBit(), play->GetBatterStrengthsMask());
    Speech_ball_LTT(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetCountBit(),
                    play->GetCountMask(), play->GetPitchTypeMask(), play->GetGameThirdMask(),
                    play->GetAimMask(), play->GetAccuracyMask());
}

// The short one about the pitcher.
void cSpeechDB::SayBallLttFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_ball_LTT_Pitcher(play->GetCountBit(), play->GetCountMask(), play->GetAimMask(),
                            play->GetPitchTypeMask(), play->GetPitchLocationMask(),
                            play->GetCheckedSwingMask(), play->GetPitcherControlMask(),
                            play->GetAccuracyMask());
    Speech_ball_LTT(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetCountBit(),
                    play->GetCountMask(), play->GetPitchTypeMask(), play->GetGameThirdMask(),
                    play->GetAimMask(), play->GetAccuracyMask());
}

// More about a ball, seen from the batter.
void cSpeechDB::SayBallCcFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_ball_cc_batter(play->GetCheckedSwingMask(), play->GetCountBit(), play->GetCountMask(),
                          play->GetAccuracyMask(), play->GetPitchLocationMask(), play->GetAimMask(),
                          play->GetPitchTypeMask());
    Speech_ball_cc(play->GetPitchLocationMask(), play->GetBatterStrengthsMask(), play->GetAimMask(),
                   play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetCheckedSwingMask(),
                   play->GetGameThirdMask(), play->GetCountMask(), play->GetPitchSpeedMask(),
                   play->GetPitchZoneMask(), play->GetFatigueLevelMask(), play->GetCountBit());
}

// More about a ball, seen from the pitcher.
void cSpeechDB::SayBallCcFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    Speech_ball_cc_pitcher(play->GetCheckedSwingMask(), play->GetCountMask(), play->GetAimMask(),
                           play->GetGameThirdMask(), play->GetAccuracyMask(), play->GetPitchTypeMask(),
                           play->GetPitchLocationMask(), play->GetBatterStrengthsMask(),
                           play->GetPitchSpeedMask(), play->GetPitchQualityMask(), play->GetFatigueLevelMask(),
                           play->GetCountBit());
    Speech_ball_cc(play->GetPitchLocationMask(), play->GetBatterStrengthsMask(), play->GetAimMask(),
                   play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetCheckedSwingMask(),
                   play->GetGameThirdMask(), play->GetCountMask(), play->GetPitchSpeedMask(),
                   play->GetPitchZoneMask(), play->GetFatigueLevelMask(), play->GetCountBit());
}

// More about a strike, seen from the batter.
void cSpeechDB::SayStrikeCcFocusOnBatter(SpeechRequest* request, PlayState* play)
{
    Speech_strike_cc_batter(play->GetAimMask(), play->GetUnusedBatterMask(),
                            play->GetGameThirdMask(), play->GetPitchZoneMask(),
                            play->GetPitchTypeMask(), play->GetAccuracyMask(),
                            play->GetPitchSpeedMask(), play->GetLeadMask(),
                            play->GetCheckedSwingMask(), play->GetSwingTimingMask(),
                            play->GetPitchLocationMask(), play->GetBatterStrengthsMask(),
                            play->GetCountMask());
    Speech_strike_cc(play->GetPitchLocationMask(), play->GetCheckedSwingMask(), play->GetAimMask(),
                     play->GetAccuracyMask(), play->GetPitchTypeMask(), play->GetGameThirdMask(),
                     play->GetPitchZoneMask(), play->GetUnusedBatterMask(),
                     play->GetPitchQualityMask(), play->GetLeadMask(), play->GetPitchSpeedMask(),
                     play->GetCountMask(), play->GetCountBit(), play->GetSwingTimingMask());
}

// More about a strike, seen from the pitcher. A pitch that missed its target is not called a miss when it
// went over the part of the zone that it was aimed at.
void cSpeechDB::SayStrikeCcFocusOnPitcher(SpeechRequest* request, PlayState* play)
{
    int location = play->GetPitchLocationMask();
    int zone = play->GetPitchZoneMask();
    int aim = play->GetAimMask();
    int accuracy = play->GetAccuracyMask();
    if (accuracy == 2) {
        if ((aim & 4) && (zone & 4) || (aim & 2) && (zone & 2)) {
            if ((aim & 8) && (zone & 8) || (aim & 0x10) && (zone & 0x10)) {
                accuracy = 0;
            }
        } else if ((aim & 1) && (zone & 1)) {
            accuracy = 0;
        }
    }
    Speech_strike_cc_pitcher(aim, play->GetRepeatedPitchMask(), play->GetGameThirdMask(), zone,
                             play->GetPitchTypeMask(), accuracy, play->GetPitchSpeedMask(),
                             play->GetPitchQualityMask(), play->GetLeadMask(), play->GetCheckedSwingMask(), location,
                             play->GetCountMask(), play->GetCountBit(), play->GetSwingTimingMask());
    Speech_strike_cc(location, play->GetCheckedSwingMask(), aim, accuracy, play->GetPitchTypeMask(),
                     play->GetGameThirdMask(), zone, play->GetRepeatedPitchMask(), play->GetPitchQualityMask(),
                     play->GetLeadMask(), play->GetPitchSpeedMask(), play->GetCountMask(), play->GetCountBit(),
                     play->GetSwingTimingMask());
}

// A strikeout on a bunt that missed.
void cSpeechDB::SayStrikeoutMissedBunt(SpeechRequest* request, PlayState* play)
{
    Speech_strikeout_level_1(play->GetAccuracyMask(), play->GetPitchTypeMask(), 0, play->GetPitchZoneMask());
}

// What the runner of a replay event did. As long as the runner is the subject, only what is about them is told.
void cSpeechDB::SayReplayedRunner(PlayState* play, TimelineEvent event)
{
    mpCommentary->SetSubject(event.mSlot, event.mBase);
    mpCommentary->SayRecap(SITUATION_SINGLE, play, -1);
    mpCommentary->SayRecap(SITUATION_DOUBLE, play, -1);
    mpCommentary->SayRecap(SITUATION_TRIPLE, play, -1);
    mpCommentary->SayRecap(SITUATION_INSIDE_PARK_HOME_RUN, play, -1);
    mpCommentary->SayRecap(SITUATION_RUN_SCORED, play, -1);
    mpCommentary->ClearSubject();
}

// The safe runner that the replay shows.
void cSpeechDB::SayGeneralSafeInReplayCc(SpeechRequest* request, PlayState* play)
{
    const TimelineEvent& event = play->mPitcher->mScene->GetLayerPlayback(1)->mArguments.mEvents[0];
    if (event.IsSet()) {
        SayReplayedRunner(play, event);
    }
}

// The runner of a cutoff play that made no out.
void cSpeechDB::SayGeneralCutoffPlayNoOutCc(SpeechRequest* request, PlayState* play)
{
    const TimelineEvent& event = play->mPitcher->mScene->GetLayerPlayback(1)->mArguments.mEvents[2];
    if (event.IsSet()) {
        SayReplayedRunner(play, event);
    }
}

// The hit that brought a run in, and the run.
void cSpeechDB::SayGeneralRbiCc(SpeechRequest* request, PlayState* play)
{
    SayGeneralHitAndOutcomeCc(request, play);
    SayGeneralRunScoredInReplayCc(request, play);
}

// The run that the replay shows: it looks for the runner of the first replay event.
void cSpeechDB::SayGeneralRunScoredInReplayCc(SpeechRequest* request, PlayState* play)
{
    const TimelineEvent& event = play->mPitcher->mScene->GetLayerPlayback(1)->mArguments.mEvents[0];
    int entry = mpCommentary->FindNext(mpCommentary->GetPlayStart(), SITUATION_RUN_SCORED);
    while (entry != -1 && mpCommentary->mEvents[entry].mDetails.mPlayer->mSlot != event.mSlot) {
        entry = mpCommentary->FindNext(entry, SITUATION_RUN_SCORED);
    }
    mpCommentary->SayRecap(SITUATION_RUN_SCORED, play, entry);
}

// The parameter for a pitch by the number that the ratings have for it. PitchTypeToMask goes by the
// ball's number.
int RatedPitchToMask(int pitch)
{
    int mask = 0;
    switch (pitch) {
    case 0:
        mask = 0x20002;
        break;
    case 1:
        mask = 0x80;
        break;
    case 2:
        mask = 0x201;
        break;
    case 3:
        mask = 0x10;
        break;
    case 4:
        mask = 0x208;
        break;
    case 5:
        mask = 0x240;
        break;
    case 6:
        mask = 0x204;
        break;
    case 7:
        mask = 0x220;
        break;
    case 8:
        mask = 0x40002;
        break;
    case 9:
        mask = 0x400;
        break;
    case 10:
        mask = 0x1000;
        break;
    case 11:
        mask = 0x300;
        break;
    case 12:
        mask = 0x10000;
        break;
    case 13:
        mask = 0x8000;
        break;
    case 14:
        mask = 0xA00;
        break;
    }
    return mask;
}

// Gives the pitches that a pitcher can throw and how good each is. It returns how many there are.
int GetPitches(cBackend*, cInGameTeam* teams, int side, int player, int** pitchTypes, int** pitchRatings)
{
    static int types[5];
    static int ratings[5];
    for (int i = 0; i < 5; i++) {
        types[i] = 0;
        ratings[i] = -1;
    }
    int count = 0;
    float rating = GetPitcherAttributeFloat(teams, 0, side, player);
    types[count] = 0;
    ratings[count++] = RatingToPoints(rating);
    int type = GetPitcherAttribute(teams, PITCHATTRIB_PITCH2_TYPE, side, player);
    if (type) {
        rating = GetPitcherAttributeFloat(teams, 1, side, player);
        types[count] = type;
        ratings[count++] = RatingToPoints(rating);
    }
    type = GetPitcherAttribute(teams, PITCHATTRIB_PITCH3_TYPE, side, player);
    if (type) {
        rating = GetPitcherAttributeFloat(teams, 2, side, player);
        types[count] = type;
        ratings[count++] = RatingToPoints(rating);
    }
    type = GetPitcherAttribute(teams, PITCHATTRIB_PITCH4_TYPE, side, player);
    if (type) {
        rating = GetPitcherAttributeFloat(teams, 3, side, player);
        types[count] = type;
        ratings[count++] = RatingToPoints(rating);
    }
    type = GetPitcherAttribute(teams, PITCHATTRIB_PITCH5_TYPE, side, player);
    if (type) {
        rating = GetPitcherAttributeFloat(teams, 4, side, player);
        types[count] = type;
        ratings[count++] = RatingToPoints(rating);
    }
    *pitchTypes = types;
    *pitchRatings = ratings;
    return count;
}

// How good the pitch that was just thrown is for this pitcher.
void cSpeechDB::SayPitcherRatedPitch(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_pitcherRatedPitch;
    cBackend* game = play->mPitcher->mScene->mBackend;
    cInGameTeam* teams = game->mGame.mState->mTeams;
    int side = play->mPitcher->mInt708;
    int* types;
    int* ratings;
    int count = GetPitches(game, teams, side, teams[side].GetPlayerAtPosition(POSITION_PITCHER), &types, &ratings);
    int thrown = play->GetPitchTypeMask();
    for (int i = 0; i < count; i++) {
        if (thrown == RatedPitchToMask(types[i])) {
            Speech_pitcherRatedPitch(RatedPitchToMask(types[i]), PitchRatingToMask(ratings[i]));
            break;
        }
    }
}

// The best pitch that the pitcher has.
void cSpeechDB::SayPitcherBestPitch(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_pitcherBestPitch;
    int best = -1;
    cBackend* game = play->mPitcher->mScene->mBackend;
    cInGameTeam* teams = game->mGame.mState->mTeams;
    int side = play->mPitcher->mInt708;
    int* types;
    int* ratings;
    int count = GetPitches(game, teams, side, teams[side].GetPlayerAtPosition(POSITION_PITCHER), &types, &ratings);
    int highest = -1;
    for (int i = 0; i < count; i++) {
        if (ratings[i] > highest) {
            highest = ratings[i];
            best = i;
        }
    }
    if (best != -1) {
        Speech_pitcherBestPitch(play->GetPitcherHandMask(), RatedPitchToMask(types[best]), 1);
    }
}

// The fastball and two other pitches that the pitcher has, with how good each is. With only two pitches the
// third pick stays -1, and the game reads in front of the lists.
void cSpeechDB::SayPitcherPitchList(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_pitcherPitchList;
    cBackend* game = play->mPitcher->mScene->mBackend;
    cInGameTeam* teams = game->mGame.mState->mTeams;
    int side = play->mPitcher->mInt708;
    int* types;
    int* ratings;
    int count = GetPitches(game, teams, side, teams[side].GetPlayerAtPosition(POSITION_PITCHER), &types, &ratings);
    int i;
    for (i = 0; i < count; i++) {
        if (RatedPitchToMask(types[i]) & 0x20000) {
            break;
        }
    }
    if (i < count && count > 1) {
        int picks[3] = { -1, -1, -1 };
        picks[0] = i;
        picks[1] = (picks[0] + 1 + RANDOM_BELOW(count - 1)) % count;
        if (count > 2) {
            do {
                picks[2] = (picks[0] + 1 + RANDOM_BELOW(count - 1)) % count;
            } while (picks[2] == picks[1]);
        }
        Speech_pitcherPitchList(RatedPitchToMask(types[picks[0]]), PitchRatingToMask(ratings[picks[0]]),
                                RatedPitchToMask(types[picks[1]]), PitchRatingToMask(ratings[picks[1]]),
                                RatedPitchToMask(types[picks[2]]), PitchRatingToMask(ratings[picks[2]]));
    }
}

// What the pitcher is good at. The first of the strengths is left out while mIsStarter of the pitcher's side is 0.
void cSpeechDB::SayPhaseOnePitcherComment(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_phase1_pitcher_comment;
    int strengths = play->GetPitcherStrengthsMask();
    if (play->mIsStarter[play->mPitcher->mInt708] == 0 && (strengths & 1)) {
        strengths &= ~1;
    }
    Speech_phase1_pitcher_comment(play->GetPitcherHandMask(), strengths);
}

// The pitcher's earned run average this season, in tenths of a run.
void cSpeechDB::SayPitcherEra(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_pitcherERA;
    Speech_pitcherERA(
        (int)((play->mPitcher->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, STATS_SEASON) + 0.05f) * 10.0f));
}

// The count.
void cSpeechDB::SayCount(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_count;
    Speech_count(play->GetCountBit());
}

// The count in fewer words, after the pitch.
void cSpeechDB::SayCountLtt(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_count_postpitch_LTT;
    Speech_count_postpitch_LTT(play->GetCountBit());
}

// The batter's doubles this season. The recordings start at ten.
void cSpeechDB::SayBatterCurrent2b(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_2b;
    cPlayer* batter = play->mBatter;
    int doubles = -1;
    if (cFESettings::Get()->IsFranchise()) {
        doubles = batter->GetBattingSplitStat(BATTING_DOUBLES, ALL_STAT_SPLITS, STATS_SEASON);
    }
    Speech_batter_current_2b(4, doubles - 10);
}

// Their triples, from five on.
void cSpeechDB::SayBatterCurrent3b(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_3b;
    cPlayer* batter = play->mBatter;
    int triples = -1;
    if (cFESettings::Get()->IsFranchise()) {
        triples = batter->GetBattingSplitStat(BATTING_TRIPLES, ALL_STAT_SPLITS, STATS_SEASON);
    }
    Speech_batter_current_3b(8, triples - 5);
}

// Their hits, from 75 on.
void cSpeechDB::SayBatterCurrentHits(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_hits;
    cPlayer* batter = play->mBatter;
    int hits = -1;
    if (cFESettings::Get()->IsFranchise()) {
        hits = (int)batter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_SEASON);
    }
    Speech_batter_current_hits(1, hits - 75);
}

// The runs that they scored, from thirty on.
void cSpeechDB::SayBatterCurrentRunsScored(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_runs_scored;
    cPlayer* batter = play->mBatter;
    int runs = -1;
    if (cFESettings::Get()->IsFranchise()) {
        runs = batter->GetBattingStat(BATTING_RUNS, STATS_SEASON);
    }
    Speech_batter_current_runs_scored(0x10, runs - 30);
}

// The bases that they stole.
void cSpeechDB::SayBatterCurrentStolenBases(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_stolen_bases;
    cPlayer* batter = play->mBatter;
    int steals = -1;
    if (cFESettings::Get()->IsFranchise()) {
        steals = batter->GetBattingStat(BATTING_STEALS, STATS_SEASON);
    }
    Speech_batter_current_stolen_bases(2, steals);
}

// Their average, runs batted in and home runs this season.
void cSpeechDB::SayBatterCurrentAvgHrRbi(SpeechRequest* request, PlayState* play)
{
    request->mEvent = SPEECH_EVENT_batter_current_avg_hr_rbi;
    int average = -1;
    int runsBattedIn = -1;
    int homeRuns = -1;
    cPlayer* batter = play->mBatter;
    if (cFESettings::Get()->IsFranchise()) {
        float hits = batter->GetBattingSplitAverage(BATTING_HITS, ALL_STAT_SPLITS, STATS_SEASON);
        float atBats = batter->GetBattingSplitAverage(BATTING_AT_BATS, ALL_STAT_SPLITS, STATS_SEASON);
        average = (int)((hits / atBats + 0.0005f) * 1000.0f);
        runsBattedIn = batter->GetBattingSplitStat(BATTING_RUNS_BATTED_IN, ALL_STAT_SPLITS, STATS_SEASON);
        homeRuns = batter->GetBattingSplitStat(BATTING_HOME_RUNS, ALL_STAT_SPLITS, STATS_SEASON);
    }
    Speech_batter_current_avg_hr_rbi(0x260, average - 200, runsBattedIn, homeRuns);
}
